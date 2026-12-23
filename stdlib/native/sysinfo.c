#include "sysinfo.h"

#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/statvfs.h>
#include <sys/utsname.h>
#include <time.h>
#include <unistd.h>

// Entries of a directory that name a number; when skip_own_fd is non-zero,
// also skip the descriptor used to read the directory itself.
static int countEntries(const char *path, uint64_t *count, int skip_own_fd)
{
    DIR *d = opendir(path);
    if (d == NULL)
        return -1;
    int own = skip_own_fd ? dirfd(d) : -1;
    uint64_t n = 0;
    struct dirent *e;
    while ((e = readdir(d)) != NULL) {
        if (e->d_name[0] < '0' || e->d_name[0] > '9')
            continue;
        if (skip_own_fd && atoi(e->d_name) == own)
            continue;
        n++;
    }
    closedir(d);
    *count = n;
    return 0;
}

#if defined(__APPLE__)
#include <mach/mach.h>
#include <net/if.h>
#include <net/if_mib.h>
#include <sys/mount.h>
#include <sys/socket.h>
#include <sys/sysctl.h>
#include <sys/time.h>

int cxy_sysinfo_memory(uint64_t *total,
                       uint64_t *available,
                       uint64_t *swapTotal,
                       uint64_t *swapFree)
{
    uint64_t memsize = 0;
    size_t len = sizeof(memsize);
    if (sysctlbyname("hw.memsize", &memsize, &len, NULL, 0) != 0)
        return -1;

    mach_port_t host = mach_host_self();
    vm_size_t pageSize = 0;
    if (host_page_size(host, &pageSize) != KERN_SUCCESS) {
        mach_port_deallocate(mach_task_self(), host);
        return -1;
    }

    vm_statistics64_data_t vm;
    mach_msg_type_number_t count = HOST_VM_INFO64_COUNT;
    if (host_statistics64(host, HOST_VM_INFO64, (host_info64_t)&vm, &count) !=
        KERN_SUCCESS) {
        mach_port_deallocate(mach_task_self(), host);
        return -1;
    }
    mach_port_deallocate(mach_task_self(), host);

    // free_count already holds the speculative pages
    *total = memsize;
    *available = ((uint64_t)vm.free_count + (uint64_t)vm.inactive_count) * pageSize;
    if (*available > memsize)
        *available = memsize;

    struct xsw_usage swap;
    len = sizeof(swap);
    if (sysctlbyname("vm.swapusage", &swap, &len, NULL, 0) == 0) {
        *swapTotal = swap.xsu_total;
        *swapFree = swap.xsu_avail;
    }
    else {
        *swapTotal = 0;
        *swapFree = 0;
    }
    return 0;
}

int cxy_sysinfo_cpu_ticks(uint64_t out[4])
{
    host_cpu_load_info_data_t info;
    mach_msg_type_number_t count = HOST_CPU_LOAD_INFO_COUNT;
    mach_port_t host = mach_host_self();
    kern_return_t kr = host_statistics(host,
                                       HOST_CPU_LOAD_INFO,
                                       (host_info_t)&info,
                                       &count);
    mach_port_deallocate(mach_task_self(), host);
    if (kr != KERN_SUCCESS)
        return -1;
    out[0] = info.cpu_ticks[CPU_STATE_USER];
    out[1] = info.cpu_ticks[CPU_STATE_NICE];
    out[2] = info.cpu_ticks[CPU_STATE_SYSTEM];
    out[3] = info.cpu_ticks[CPU_STATE_IDLE];
    return 0;
}

int cxy_sysinfo_self_memory(uint64_t *rss, uint64_t *virtualSize)
{
    mach_task_basic_info_data_t info;
    mach_msg_type_number_t count = MACH_TASK_BASIC_INFO_COUNT;
    if (task_info(mach_task_self(), MACH_TASK_BASIC_INFO, (task_info_t)&info, &count) !=
        KERN_SUCCESS)
        return -1;
    *rss = info.resident_size;
    *virtualSize = info.virtual_size;
    return 0;
}

int cxy_sysinfo_open_fds(uint64_t *count)
{
    return countEntries("/dev/fd", count, 1);
}

int cxy_sysinfo_threads(uint64_t *count)
{
    thread_act_array_t threads;
    mach_msg_type_number_t n = 0;
    task_t self = mach_task_self();
    if (task_threads(self, &threads, &n) != KERN_SUCCESS)
        return -1;
    for (mach_msg_type_number_t i = 0; i < n; i++)
        mach_port_deallocate(self, threads[i]);
    vm_deallocate(self, (vm_address_t)threads, n * sizeof(thread_t));
    *count = n;
    return 0;
}

int cxy_sysinfo_cpu_cores(uint64_t *out, int max)
{
    if (max <= 0 || out == NULL)
        return 0;
    natural_t n = 0;
    processor_info_array_t info = NULL;
    mach_msg_type_number_t count = 0;
    mach_port_t host = mach_host_self();
    kern_return_t kr = host_processor_info(host, PROCESSOR_CPU_LOAD_INFO, &n, &info, &count);
    mach_port_deallocate(mach_task_self(), host);
    if (kr != KERN_SUCCESS)
        return -1;
    processor_cpu_load_info_t load = (processor_cpu_load_info_t)info;
    for (natural_t i = 0; i < n && i < (natural_t)max; i++) {
        out[i * 4] = load[i].cpu_ticks[CPU_STATE_USER];
        out[i * 4 + 1] = load[i].cpu_ticks[CPU_STATE_NICE];
        out[i * 4 + 2] = load[i].cpu_ticks[CPU_STATE_SYSTEM];
        out[i * 4 + 3] = load[i].cpu_ticks[CPU_STATE_IDLE];
    }
    vm_deallocate(mach_task_self(), (vm_address_t)info, count * sizeof(integer_t));
    return n < (natural_t)max ? (int)n : max;
}

// getifaddrs and the routing socket list give 32 bit byte counters here, the
// interface MIB gives 64 bit ones
int cxy_sysinfo_net(char *names, uint64_t *values, int max)
{
    if (max <= 0 || names == NULL || values == NULL)
        return 0;
    int count = 0;
    size_t len = sizeof(count);
    int countMib[5] = {CTL_NET, PF_LINK, NETLINK_GENERIC, IFMIB_SYSTEM, IFMIB_IFCOUNT};
    if (sysctl(countMib, 5, &count, &len, NULL, 0) != 0)
        return -1;

    int n = 0;
    for (int index = 1; index <= count && n < max; index++) {
        struct ifmibdata d;
        len = sizeof(d);
        int mib[6] = {CTL_NET, PF_LINK, NETLINK_GENERIC, IFMIB_IFDATA, index, IFDATA_GENERAL};
        if (sysctl(mib, 6, &d, &len, NULL, 0) != 0)
            continue;
        snprintf(names + (size_t)n * 32, 32, "%s", d.ifmd_name);
        uint64_t *v = values + (size_t)n * 8;
        v[0] = d.ifmd_data.ifi_ibytes;
        v[1] = d.ifmd_data.ifi_ipackets;
        v[2] = d.ifmd_data.ifi_ierrors;
        v[3] = d.ifmd_data.ifi_iqdrops;
        v[4] = d.ifmd_data.ifi_obytes;
        v[5] = d.ifmd_data.ifi_opackets;
        v[6] = d.ifmd_data.ifi_oerrors;
        v[7] = d.ifmd_snd_drops;
        n++;
    }
    return n;
}

// Thread-safe getfsstat snapshot into a caller-owned heap buffer (replaces non-reentrant getmntinfo).
static int getfsstatSnapshot(struct statfs **outList)
{
    *outList = NULL;
    int count = getfsstat(NULL, 0, MNT_NOWAIT);
    if (count < 0)
        return -1;
    if (count == 0)
        return 0;

    int cap = count + 8;
    for (int attempt = 0; attempt < 4; attempt++) {
        size_t bytes = (size_t)cap * sizeof(struct statfs);
        struct statfs *buf = (struct statfs *)malloc(bytes);
        if (buf == NULL)
            return -1;
        int n = getfsstat(buf, (int)bytes, MNT_NOWAIT);
        if (n < 0) {
            free(buf);
            return -1;
        }
        if (n < cap || attempt == 3) {
            *outList = buf;
            return n;
        }
        free(buf);
        cap *= 2;
    }
    return -1;
}

int cxy_sysinfo_mount_count(void)
{
    return getfsstat(NULL, 0, MNT_NOWAIT);
}

int cxy_sysinfo_mount_at(int index,
                         char *device,
                         char *mountPoint,
                         char *fsType,
                         size_t size,
                         int *readOnly)
{
    if (index < 0 || device == NULL || mountPoint == NULL ||
        fsType == NULL || readOnly == NULL || size == 0)
        return -1;
    struct statfs *list = NULL;
    int n = getfsstatSnapshot(&list);
    if (n < 0 || index >= n) {
        free(list);
        return -1;
    }
    snprintf(device, size, "%s", list[index].f_mntfromname);
    snprintf(mountPoint, size, "%s", list[index].f_mntonname);
    snprintf(fsType, size, "%s", list[index].f_fstypename);
    *readOnly = (list[index].f_flags & MNT_RDONLY) != 0;
    free(list);
    return 0;
}

// Single-snapshot macOS mount listing using getfsstat() (O(N), thread-safe, no TOCTOU).
int cxy_sysinfo_mounts(char *devices,
                       char *mountPoints,
                       char *fsTypes,
                       int *readOnly,
                       size_t fieldSize,
                       int max,
                       int *totalOut)
{
    struct statfs *list = NULL;
    int n = getfsstatSnapshot(&list);
    if (n < 0)
        return -1;
    if (totalOut != NULL)
        *totalOut = n;
    if (max <= 0 || devices == NULL || mountPoints == NULL ||
        fsTypes == NULL || readOnly == NULL || fieldSize == 0) {
        free(list);
        return 0;
    }
    int copied = n < max ? n : max;
    for (int i = 0; i < copied; i++) {
        snprintf(devices + (size_t)i * fieldSize, fieldSize, "%s", list[i].f_mntfromname);
        snprintf(mountPoints + (size_t)i * fieldSize, fieldSize, "%s", list[i].f_mntonname);
        snprintf(fsTypes + (size_t)i * fieldSize, fieldSize, "%s", list[i].f_fstypename);
        readOnly[i] = (list[i].f_flags & MNT_RDONLY) != 0;
    }
    free(list);
    return copied;
}

int cxy_sysinfo_uptime(uint64_t *seconds)
{
    struct timeval boot;
    size_t len = sizeof(boot);
    int mib[2] = {CTL_KERN, KERN_BOOTTIME};
    if (sysctl(mib, 2, &boot, &len, NULL, 0) != 0 || boot.tv_sec == 0)
        return -1;
    time_t now = time(NULL);
    *seconds = now > boot.tv_sec ? (uint64_t)(now - boot.tv_sec) : 0;
    return 0;
}
#else
int cxy_sysinfo_memory(uint64_t *total,
                       uint64_t *available,
                       uint64_t *swapTotal,
                       uint64_t *swapFree)
{
    (void)total;
    (void)available;
    (void)swapTotal;
    (void)swapFree;
    return -1;
}

int cxy_sysinfo_cpu_ticks(uint64_t out[4])
{
    (void)out;
    return -1;
}

int cxy_sysinfo_uptime(uint64_t *seconds)
{
    (void)seconds;
    return -1;
}

// Linux reads /proc/stat, /proc/net/dev and /proc/self/mounts in sysinfo.cxy
int cxy_sysinfo_mount_count(void)
{
    return -1;
}

int cxy_sysinfo_mount_at(int index,
                         char *device,
                         char *mountPoint,
                         char *fsType,
                         size_t size,
                         int *readOnly)
{
    (void)index;
    (void)device;
    (void)mountPoint;
    (void)fsType;
    (void)size;
    (void)readOnly;
    return -1;
}

int cxy_sysinfo_mounts(char *devices,
                       char *mountPoints,
                       char *fsTypes,
                       int *readOnly,
                       size_t fieldSize,
                       int max,
                       int *totalOut)
{
    (void)devices;
    (void)mountPoints;
    (void)fsTypes;
    (void)readOnly;
    (void)fieldSize;
    (void)max;
    if (totalOut != NULL)
        *totalOut = 0;
    return -1;
}

int cxy_sysinfo_cpu_cores(uint64_t *out, int max)
{
    (void)out;
    (void)max;
    return -1;
}

int cxy_sysinfo_net(char *names, uint64_t *values, int max)
{
    (void)names;
    (void)values;
    (void)max;
    return -1;
}

// Linux reads /proc/self/statm in sysinfo.cxy
int cxy_sysinfo_self_memory(uint64_t *rss, uint64_t *virtualSize)
{
    (void)rss;
    (void)virtualSize;
    return -1;
}

int cxy_sysinfo_open_fds(uint64_t *count)
{
    return countEntries("/proc/self/fd", count, 1);
}

int cxy_sysinfo_threads(uint64_t *count)
{
    return countEntries("/proc/self/task", count, 0);
}
#endif

int cxy_sysinfo_peak_rss(uint64_t *bytes)
{
    struct rusage ru;
    if (getrusage(RUSAGE_SELF, &ru) != 0)
        return -1;
    // ru_maxrss is bytes on macOS and kilobytes elsewhere
#if defined(__APPLE__)
    *bytes = (uint64_t)ru.ru_maxrss;
#else
    *bytes = (uint64_t)ru.ru_maxrss * 1024;
#endif
    return 0;
}

int cxy_sysinfo_self_cpu(uint64_t *userUs, uint64_t *systemUs)
{
    struct rusage ru;
    if (getrusage(RUSAGE_SELF, &ru) != 0)
        return -1;
    *userUs = (uint64_t)ru.ru_utime.tv_sec * 1000000 + (uint64_t)ru.ru_utime.tv_usec;
    *systemUs = (uint64_t)ru.ru_stime.tv_sec * 1000000 + (uint64_t)ru.ru_stime.tv_usec;
    return 0;
}

int cxy_sysinfo_disk(const char *path, uint64_t out[5])
{
    struct statvfs s;
    if (statvfs(path, &s) != 0)
        return -1;
    uint64_t unit = s.f_frsize ? s.f_frsize : s.f_bsize;
    out[0] = (uint64_t)s.f_blocks * unit;
    out[1] = (uint64_t)s.f_bfree * unit;
    out[2] = (uint64_t)s.f_bavail * unit;
    out[3] = (uint64_t)s.f_files;
    out[4] = (uint64_t)s.f_ffree;
    return 0;
}

int cxy_sysinfo_monotonic_us(uint64_t *us)
{
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0)
        return -1;
    *us = (uint64_t)ts.tv_sec * 1000000 + (uint64_t)ts.tv_nsec / 1000;
    return 0;
}

int cxy_sysinfo_page_size(void)
{
    long n = sysconf(_SC_PAGESIZE);
    return n > 0 ? (int)n : 4096;
}

int cxy_sysinfo_platform(void)
{
#if defined(__APPLE__)
    return 1;
#elif defined(__linux__)
    return 2;
#else
    return 0;
#endif
}

int cxy_sysinfo_cpus(void)
{
    long n = sysconf(_SC_NPROCESSORS_ONLN);
    return n > 0 ? (int)n : 1;
}

int cxy_sysinfo_loadavg(double out[3])
{
    return getloadavg(out, 3) == 3 ? 0 : -1;
}

static void copyField(char *dst, const char *src, size_t size)
{
    snprintf(dst, size, "%s", src);
}

int cxy_sysinfo_uname(char *sysname,
                      char *release,
                      char *machine,
                      char *nodename,
                      size_t size)
{
    struct utsname u;
    if (uname(&u) != 0)
        return -1;
    copyField(sysname, u.sysname, size);
    copyField(release, u.release, size);
    copyField(machine, u.machine, size);
    copyField(nodename, u.nodename, size);
    return 0;
}
