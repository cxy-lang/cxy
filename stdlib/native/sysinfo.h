#pragma once

#include <stddef.h>
#include <stdint.h>

// Host metrics that need system calls. Each returns 0 on success and -1 on failure,
// including on a system that does not have it: the Linux metrics are read from /proc
// by stdlib/sysinfo.cxy.

// macOS: total memory, memory that can be used without swapping (free and inactive
// pages), swap. All in bytes.
int cxy_sysinfo_memory(uint64_t *total,
                       uint64_t *available,
                       uint64_t *swapTotal,
                       uint64_t *swapFree);

// macOS: out = user, nice, system, idle ticks since boot. They are 32 bit counters.
int cxy_sysinfo_cpu_ticks(uint64_t out[4]);

// macOS: seconds since boot
int cxy_sysinfo_uptime(uint64_t *seconds);

// This process: bytes of resident and virtual memory (macOS; Linux reads /proc/self/statm)
int cxy_sysinfo_self_memory(uint64_t *rss, uint64_t *virtualSize);

// This process: the most resident memory it has used, in bytes on every platform
int cxy_sysinfo_peak_rss(uint64_t *bytes);

// This process: user and system CPU time in microseconds
int cxy_sysinfo_self_cpu(uint64_t *userUs, uint64_t *systemUs);

// Space of the file system that holds `path`, in bytes and inodes:
// out = total, free, available to a user, inodes, free inodes
int cxy_sysinfo_disk(const char *path, uint64_t out[5]);

// macOS: user, nice, system, idle ticks of each cpu, 4 values per cpu in `out`.
// Returns the number of cpus, or -1.
int cxy_sysinfo_cpu_cores(uint64_t *out, int max);

// macOS: the network interfaces. `names` has 32 bytes per interface and `values` 8:
// rx bytes, packets, errors, drops, tx bytes, packets, errors, drops.
// Returns the number of interfaces, or -1.
int cxy_sysinfo_net(char *names, uint64_t *values, int max);

// macOS: the mounted file systems. `mount_at` copies the device, mount point and type of
// entry `index` (each cut to `size` bytes) and says whether it is read only.
int cxy_sysinfo_mount_count(void);
int cxy_sysinfo_mount_at(int index,
                         char *device,
                         char *mountPoint,
                         char *fsType,
                         size_t size,
                         int *readOnly);

// A clock that only goes forward, in microseconds
int cxy_sysinfo_monotonic_us(uint64_t *us);

// Size of a memory page in bytes
int cxy_sysinfo_page_size(void);

// This process: open file descriptors, not counting the one used to count
int cxy_sysinfo_open_fds(uint64_t *count);

// This process: number of threads
int cxy_sysinfo_threads(uint64_t *count);

// 1 on macOS, 2 on Linux, 0 on any other system: sysinfo reads the sources of those two
int cxy_sysinfo_platform(void);

// Number of processors that are online
int cxy_sysinfo_cpus(void);

// The load average of the last 1, 5 and 15 minutes
int cxy_sysinfo_loadavg(double out[3]);

// uname(3), each field is cut to `size` bytes and ends in a NUL
int cxy_sysinfo_uname(char *sysname,
                      char *release,
                      char *machine,
                      char *nodename,
                      size_t size);
