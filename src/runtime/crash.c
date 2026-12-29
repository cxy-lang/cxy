/* Cxy crash handler, stack trace printer, and Cxy RC memory introspection.
 *
 * Designed to be 100% async-signal-safe:
 *   - Uses a static 64 KiB alternate signal stack (sigaltstack) so stack overflows
 *     are diagnosed cleanly without double-faulting.
 *   - Performs zero malloc/stdio allocations inside signal context; writes via
 *     stack-buffered raw write(2, ...).
 *   - Probes arbitrary addresses only through non-faulting kernel memory reads
 *     (mach_vm_read_overwrite on macOS, process_vm_readv on Linux).
 *   - Pre-warms backtrace() in its startup constructor.
 *   - Restores SIG_DFL and re-raises the original signal so exit codes (128+sig),
 *     debuggers, and OS crash reports remain intact.
 *
 * Environment controls:
 *   CXY_CRASH_HANDLER=0     Disable signal handler installation.
 *   CXY_CRASH_SYMBOLIZE=1   Also spawn atos/addr2line for exact intra-function lines.
 *
 * Can be compiled standalone (linked into embedded/sharded executables) or
 * `#include`d into `cxy_rt.c` with `#define CXY_CRASH_IN_SHARED_RT 1`.
 */

#ifndef CXY_CRASH_IN_SHARED_RT
#if defined(__linux__) && !defined(_GNU_SOURCE)
#define _GNU_SOURCE
#endif
#if defined(__APPLE__) && !defined(_DARWIN_C_SOURCE)
#define _DARWIN_C_SOURCE
#endif
#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#define CXY_CRASH_EXPORT
#else
#define CXY_CRASH_EXPORT CXY_RT_EXPORT
#endif

#include <signal.h>
#if defined(__APPLE__) || defined(__GLIBC__)
#define CXY_HAVE_EXECINFO 1
#include <execinfo.h>
#else
#define CXY_HAVE_EXECINFO 0
#endif
#include <dlfcn.h>
#include <sys/wait.h>

#if defined(__APPLE__)
#include <mach/mach.h>
#include <mach/mach_vm.h>
#include <sys/ucontext.h>
#elif defined(__linux__)
#include <sys/uio.h>
#include <ucontext.h>
#endif

/* ------------------------------------------- mirrored runtime ABI structs */

typedef struct __CxyCrashTypeInfo {
    const char *name;
    uint64_t size;
    uint32_t align, kind;
    void (*deinit)(void *obj);
    void (*dropFields)(void *obj);
    void (*visit)(void *obj, void *visitor);
    uint32_t index;
} __CxyCrashTypeInfo;

typedef struct __CxyCrashSite {
    const char *file;
    uint32_t line, column;
    const char *function;
    uint32_t index;
} __CxyCrashSite;

typedef struct __attribute__((aligned(16))) __CxyCrashObjHeader {
    uint32_t strong;
    uint32_t weakFlags;
    const __CxyCrashTypeInfo *type;
} __CxyCrashObjHeader;

typedef struct __attribute__((aligned(16))) __CxyCrashTraceHeader {
    const __CxyCrashSite *site;
    uint64_t birthTick;
    void *prev, *next;
    void *list;
    uint64_t size;
    uint32_t kind;
    uint32_t reserved;
    uint64_t stackId;
} __CxyCrashTraceHeader;

typedef struct __CxyCrashSymEntry {
    const void *addr;
    const char *name;
    const char *cName;
    const char *file;
    uint32_t line;
} __CxyCrashSymEntry;

typedef struct __CxyCrashTypeEntry {
    const char *cName;
    const char *name;
    uint8_t isClass;
} __CxyCrashTypeEntry;

_Static_assert(sizeof(__CxyCrashObjHeader) == 16, "crash ObjHeader size mismatch");
_Static_assert(sizeof(__CxyCrashTraceHeader) == 64, "crash TraceHeader size mismatch");

#define CXY_CR_F_DYING       0x01U
#define CXY_CR_F_CONSTRUCTED 0x02U
#define CXY_CR_F_SHARED      0x04U
#define CXY_CR_F_LEGACY      0x08U
#define CXY_CR_CANARY        0x60U
#define CXY_CR_CANARY_MASK   0xF0U
#define CXY_CR_DEAD          0xDEADDEADU
#define CXY_CR_WEAK_SHIFT    8U
#define CXY_CR_RC_SATURATED  0xC0000000U

/* ------------------------------------------- registered runtime metadata */

#define CXY_CR_MAX_SYMTABS 16
#define CXY_CR_MAX_FRAMES  64
#define CXY_CR_ALTSTACK_SZ 65536

typedef struct __CxyCrashSymTabSlot {
    const __CxyCrashSymEntry *syms;
    uint32_t symCount;
    const __CxyCrashTypeEntry *types;
    uint32_t typeCount;
    const void *imageBase;
} __CxyCrashSymTabSlot;

static struct {
    void *const *quarantine;
    uint32_t quarantineSlots;
    uint32_t tracePrefix;
    void (*traceDump)(void *ptr);
} __cxy_cr_mm;

static __CxyCrashSymTabSlot __cxy_cr_symtabs[CXY_CR_MAX_SYMTABS];
static uint32_t __cxy_cr_symtab_len = 0;

static pthread_t __cxy_cr_main_thread;
static uintptr_t __cxy_cr_main_stack_low = 0;
static uintptr_t __cxy_cr_main_stack_high = 0;

static int __cxy_cr_symbolize = 0;
static int __cxy_cr_handled_panic = 0;
static int __cxy_cr_in_handler = 0;
static unsigned char __cxy_cr_altstack[CXY_CR_ALTSTACK_SZ];

/* ----------------------------------------- async-signal-safe stderr writer */

typedef struct __CxyCrBuf {
    char data[512];
    size_t len;
} __CxyCrBuf;

static void cr_flush(__CxyCrBuf *b)
{
    if (b->len > 0) {
        ssize_t r = write(2, b->data, b->len);
        (void)r;
        b->len = 0;
    }
}

static void cr_putc(__CxyCrBuf *b, char c)
{
    if (b->len >= sizeof(b->data))
        cr_flush(b);
    b->data[b->len++] = c;
}

static void cr_puts(__CxyCrBuf *b, const char *s)
{
    if (!s)
        return;
    while (*s) {
        if (b->len >= sizeof(b->data))
            cr_flush(b);
        b->data[b->len++] = *s++;
    }
}

static void cr_put_u64(__CxyCrBuf *b, uint64_t v)
{
    char tmp[24];
    int pos = 0;
    if (v == 0) {
        cr_putc(b, '0');
        return;
    }
    while (v > 0 && pos < (int)sizeof(tmp)) {
        tmp[pos++] = (char)('0' + (v % 10));
        v /= 10;
    }
    while (pos > 0)
        cr_putc(b, tmp[--pos]);
}

static void cr_put_hex(__CxyCrBuf *b, uint64_t v, int minDigits)
{
    static const char HEX[] = "0123456789abcdef";
    char tmp[16];
    int pos = 0;
    if (v == 0) {
        tmp[pos++] = '0';
    } else {
        while (v > 0 && pos < 16) {
            tmp[pos++] = HEX[v & 0xFU];
            v >>= 4;
        }
    }
    cr_puts(b, "0x");
    while (pos < minDigits)
        tmp[pos++] = '0';
    while (pos > 0)
        cr_putc(b, tmp[--pos]);
}

static void cr_put_ptr(__CxyCrBuf *b, const void *p)
{
    cr_put_hex(b, (uint64_t)(uintptr_t)p, (int)(sizeof(void *) * 2));
}

static const char *cr_basename(const char *path)
{
    if (!path)
        return "<unknown>";
    const char *last = path;
    for (const char *p = path; *p; p++) {
        if (*p == '/')
            last = p + 1;
    }
    return *last ? last : path;
}

static int cr_streq(const char *a, const char *b)
{
    if (!a || !b)
        return 0;
    while (*a && *b) {
        if (*a != *b)
            return 0;
        a++;
        b++;
    }
    return *a == *b;
}

/* ------------------------------------------- safe non-faulting memory read */

static int cr_safe_read(const void *addr, void *out, size_t len)
{
    if (!addr || !out || len == 0)
        return 0;
    uintptr_t p = (uintptr_t)addr;
    if (p < 0x1000U)
        return 0;
#if defined(__APPLE__)
    mach_vm_size_t outSize = 0;
    kern_return_t kr = mach_vm_read_overwrite(
        mach_task_self(),
        (mach_vm_address_t)p,
        (mach_vm_size_t)len,
        (mach_vm_address_t)(uintptr_t)out,
        &outSize);
    return kr == KERN_SUCCESS && outSize == (mach_vm_size_t)len;
#elif defined(__linux__)
    struct iovec local = { .iov_base = out, .iov_len = len };
    struct iovec remote = { .iov_base = (void *)p, .iov_len = len };
    ssize_t n = process_vm_readv(getpid(), &local, 1, &remote, 1, 0);
    return n == (ssize_t)len;
#else
    (void)p;
    return 0;
#endif
}

/* Safely reads a printable NUL-terminated C string without crossing unmapped pages. */
static int cr_safe_read_str(const char *remote, char *buf, size_t cap)
{
    if (!remote || !buf || cap < 2)
        return 0;
    uintptr_t p = (uintptr_t)remote;
    if (p < 0x1000U)
        return 0;
    size_t out = 0;
    while (out + 1 < cap) {
        size_t pageRem = 4096U - (size_t)((p + out) & 4095U);
        size_t want = cap - 1 - out;
        if (want > 64)
            want = 64;
        if (want > pageRem)
            want = pageRem;
        char chunk[64];
        if (!cr_safe_read((const void *)(p + out), chunk, want))
            return 0;
        for (size_t i = 0; i < want; i++) {
            unsigned char ch = (unsigned char)chunk[i];
            if (ch == 0) {
                buf[out] = '\0';
                return out > 0;
            }
            if (ch < 0x20U || ch > 0x7EU)
                return 0;
            buf[out++] = (char)ch;
        }
    }
    buf[out] = '\0';
    return out > 0;
}

/* ------------------------------------------- symbol & type lookup helpers */

static const char *cr_pretty_type_name(const char *cName)
{
    if (!cName)
        return "<unknown>";
    uint32_t nTabs = __atomic_load_n(&__cxy_cr_symtab_len, __ATOMIC_ACQUIRE);
    for (uint32_t t = 0; t < nTabs; t++) {
        const __CxyCrashTypeEntry *entries = __cxy_cr_symtabs[t].types;
        uint32_t count = __cxy_cr_symtabs[t].typeCount;
        if (!entries)
            continue;
        for (uint32_t i = 0; i < count; i++) {
            if (entries[i].cName && cr_streq(entries[i].cName, cName))
                return entries[i].name ? entries[i].name : cName;
        }
    }
    return cName;
}

static const __CxyCrashSymEntry *cr_lookup_sym(const void *pc, const Dl_info *dli)
{
    uintptr_t target = (uintptr_t)pc;
    uint32_t nTabs = __atomic_load_n(&__cxy_cr_symtab_len, __ATOMIC_ACQUIRE);
    const __CxyCrashSymEntry *best = NULL;
    uintptr_t bestDiff = (uintptr_t)65536U;

    for (uint32_t t = 0; t < nTabs; t++) {
        const __CxyCrashSymEntry *syms = __cxy_cr_symtabs[t].syms;
        uint32_t count = __cxy_cr_symtabs[t].symCount;
        const void *imgBase = __cxy_cr_symtabs[t].imageBase;
        if (!syms || count == 0)
            continue;
        /* If dladdr identified a different image, skip this table. */
        if (dli && dli->dli_fbase && imgBase && dli->dli_fbase != imgBase)
            continue;

        for (uint32_t i = 0; i < count; i++) {
            uintptr_t fnAddr = (uintptr_t)syms[i].addr;
            if (!fnAddr)
                continue;
            /* Exact symbol start match against dladdr is authoritative. */
            if (dli && dli->dli_saddr && (uintptr_t)dli->dli_saddr == fnAddr)
                return &syms[i];
            if (target >= fnAddr) {
                uintptr_t diff = target - fnAddr;
                if (diff < bestDiff) {
                    bestDiff = diff;
                    best = &syms[i];
                }
            }
        }
    }
    /* Avoid misattributing a nearby C runtime symbol if dladdr gave a distinct saddr. */
    if (best && dli && dli->dli_saddr && (uintptr_t)dli->dli_saddr > (uintptr_t)best->addr)
        return NULL;
    return best;
}

/* ------------------------------------------- memory introspection smarts */

static void cr_print_trace_site(__CxyCrBuf *b, const void *hdrAddr, uint32_t tracePrefix)
{
    if (tracePrefix != sizeof(__CxyCrashTraceHeader))
        return;
    const void *traceAddr = (const char *)hdrAddr - sizeof(__CxyCrashTraceHeader);
    __CxyCrashTraceHeader th;
    if (!cr_safe_read(traceAddr, &th, sizeof(th)) || !th.site)
        return;
    __CxyCrashSite site;
    if (!cr_safe_read(th.site, &site, sizeof(site)))
        return;
    char fileBuf[160];
    char funcBuf[128];
    if (!cr_safe_read_str(site.file, fileBuf, sizeof(fileBuf)))
        return;
    cr_puts(b, "  allocated  : ");
    cr_puts(b, fileBuf);
    cr_putc(b, ':');
    cr_put_u64(b, site.line);
    if (site.column > 0) {
        cr_putc(b, ':');
        cr_put_u64(b, site.column);
    }
    if (cr_safe_read_str(site.function, funcBuf, sizeof(funcBuf))) {
        cr_puts(b, " in ");
        cr_puts(b, funcBuf);
    }
    cr_putc(b, '\n');
}

static int cr_check_quarantine(__CxyCrBuf *b, uintptr_t faultAddr)
{
    void *const *q = __atomic_load_n(&__cxy_cr_mm.quarantine, __ATOMIC_ACQUIRE);
    uint32_t slots = __cxy_cr_mm.quarantineSlots;
    uint32_t prefix = __cxy_cr_mm.tracePrefix;
    if (!q || slots == 0)
        return 0;

    int nearFound = 0;
    uintptr_t nearObj = 0;
    int64_t nearDelta = 0;
    uint64_t nearSize = 0;
    char nearType[128];
    const void *nearHdr = NULL;
    nearType[0] = '\0';

    for (uint32_t i = 0; i < slots; i++) {
        void *base = NULL;
        if (!cr_safe_read(&q[i], &base, sizeof(base)) || !base)
            continue;
        uintptr_t baseAddr = (uintptr_t)base;
        uintptr_t hdrAddr = baseAddr + prefix;
        uintptr_t objAddr = hdrAddr + sizeof(__CxyCrashObjHeader);

        __CxyCrashObjHeader hdr;
        if (!cr_safe_read((const void *)hdrAddr, &hdr, sizeof(hdr)))
            continue;

        uint64_t objSize = 0;
        char typeName[128];
        typeName[0] = '\0';

        if ((hdr.weakFlags == CXY_CR_DEAD || !(hdr.weakFlags & CXY_CR_F_LEGACY)) && hdr.type != NULL) {
            __CxyCrashTypeInfo ti;
            if (cr_safe_read(hdr.type, &ti, sizeof(ti))) {
                if (ti.size <= (64ULL * 1024ULL * 1024ULL))
                    objSize = ti.size;
                if (ti.name)
                    cr_safe_read_str(ti.name, typeName, sizeof(typeName));
            }
        }
        if (objSize == 0 && prefix == sizeof(__CxyCrashTraceHeader)) {
            __CxyCrashTraceHeader th;
            if (cr_safe_read(base, &th, sizeof(th)) && th.size <= (64ULL * 1024ULL * 1024ULL))
                objSize = th.size;
        }
        if (objSize == 0)
            objSize = 64;

        if (faultAddr >= baseAddr && faultAddr < objAddr + objSize) {
            cr_puts(b, "  diagnosis  : USE-AFTER-FREE (");
            if (faultAddr >= objAddr) {
                cr_putc(b, '+');
                cr_put_u64(b, (uint64_t)(faultAddr - objAddr));
                cr_puts(b, " bytes inside recently-freed ");
            } else {
                cr_puts(b, "inside header of recently-freed ");
            }
            if (typeName[0]) {
                cr_putc(b, '\'');
                cr_puts(b, cr_pretty_type_name(typeName));
                cr_puts(b, "' object");
            } else {
                cr_puts(b, "Cxy object");
            }
            cr_puts(b, " at ");
            cr_put_ptr(b, (const void *)objAddr);
            cr_puts(b, ", size ");
            cr_put_u64(b, objSize);
            cr_puts(b, " bytes, quarantined)\n");
            cr_print_trace_site(b, (const void *)hdrAddr, prefix);
            return 1;
        }

        /* Track closest near-miss within 256 bytes (OOB before/after freed object). */
        if (!nearFound) {
            if (faultAddr >= objAddr + objSize && faultAddr < objAddr + objSize + 256U) {
                nearFound = 1;
                nearObj = objAddr;
                nearDelta = (int64_t)(faultAddr - (objAddr + objSize));
                nearSize = objSize;
                nearHdr = (const void *)hdrAddr;
                memcpy(nearType, typeName, sizeof(nearType));
            } else if (faultAddr < baseAddr && baseAddr - faultAddr <= 256U) {
                nearFound = 1;
                nearObj = objAddr;
                nearDelta = -(int64_t)(baseAddr - faultAddr);
                nearSize = objSize;
                nearHdr = (const void *)hdrAddr;
                memcpy(nearType, typeName, sizeof(nearType));
            }
        }
    }

    if (nearFound) {
        cr_puts(b, "  memory note: address is ");
        if (nearDelta >= 0) {
            cr_put_u64(b, (uint64_t)nearDelta);
            cr_puts(b, " bytes past end of recently-freed ");
        } else {
            cr_put_u64(b, (uint64_t)(-nearDelta));
            cr_puts(b, " bytes before recently-freed ");
        }
        if (nearType[0]) {
            cr_putc(b, '\'');
            cr_puts(b, cr_pretty_type_name(nearType));
            cr_putc(b, '\'');
        } else {
            cr_puts(b, "Cxy object");
        }
        cr_puts(b, " at ");
        cr_put_ptr(b, (const void *)nearObj);
        cr_puts(b, " (size ");
        cr_put_u64(b, nearSize);
        cr_puts(b, ")\n");
        cr_print_trace_site(b, nearHdr, prefix);
        return 1;
    }
    return 0;
}

static int cr_probe_cxy_object(__CxyCrBuf *b, uintptr_t addr, int exactOnly)
{
    if (addr < 0x10000U)
        return 0;
    uintptr_t aligned = addr & ~(uintptr_t)0xFULL;
    uint32_t maxBack = exactOnly ? 0U : 256U;
    uint32_t prefix = __cxy_cr_mm.tracePrefix;

    for (uint32_t back = 0; back <= maxBack; back += 16U) {
        if (aligned < back + sizeof(__CxyCrashObjHeader))
            break;
        uintptr_t candObj = aligned - back;
        uintptr_t hdrAddr = candObj - sizeof(__CxyCrashObjHeader);
        __CxyCrashObjHeader hdr;
        if (!cr_safe_read((const void *)hdrAddr, &hdr, sizeof(hdr)))
            continue;

        int isDead = (hdr.weakFlags == CXY_CR_DEAD);
        int isLiveCanary = ((hdr.weakFlags & CXY_CR_CANARY_MASK) == CXY_CR_CANARY) &&
                           (hdr.strong <= CXY_CR_RC_SATURATED);
        if (!isDead && !isLiveCanary)
            continue;

        char typeName[128];
        typeName[0] = '\0';
        uint64_t objSize = 0;
        int hasValidType = 0;

        if ((isDead || !(hdr.weakFlags & CXY_CR_F_LEGACY)) && hdr.type != NULL) {
            __CxyCrashTypeInfo ti;
            if (cr_safe_read(hdr.type, &ti, sizeof(ti)) &&
                ti.size <= (64ULL * 1024ULL * 1024ULL) &&
                ti.name != NULL &&
                cr_safe_read_str(ti.name, typeName, sizeof(typeName))) {
                objSize = ti.size;
                hasValidType = 1;
            }
        }

        /* When scanning backwards, require a validated __TypeInfo whose bounds cover addr. */
        if (!exactOnly) {
            if (!hasValidType)
                continue;
            if (objSize > 0 && addr >= candObj + objSize)
                continue;
        }

        cr_puts(b, "  cxy object : ");
        if (hasValidType) {
            cr_puts(b, cr_pretty_type_name(typeName));
        } else if (hdr.weakFlags & CXY_CR_F_LEGACY) {
            cr_puts(b, "<legacy smart ptr>");
        } else {
            cr_puts(b, "<unknown type>");
        }
        cr_puts(b, " @ ");
        cr_put_ptr(b, (const void *)candObj);
        if (addr > candObj || objSize > 0) {
            cr_puts(b, " (+");
            cr_put_u64(b, (uint64_t)(addr - candObj));
            if (objSize > 0) {
                cr_puts(b, " / ");
                cr_put_u64(b, objSize);
            }
            cr_puts(b, " bytes)");
        }
        cr_putc(b, '\n');

        cr_puts(b, "  rc header  : strong=");
        cr_put_u64(b, hdr.strong);
        if (isDead) {
            cr_puts(b, ", state=FREED (0xDEADDEAD — use-after-free / double-drop)\n");
        } else {
            uint32_t weakCnt = hdr.weakFlags >> CXY_CR_WEAK_SHIFT;
            cr_puts(b, ", weak=");
            cr_put_u64(b, weakCnt);
            cr_puts(b, ", state=");
            if (hdr.weakFlags & CXY_CR_F_DYING) {
                cr_puts(b, "DYING (zombie — destructor ran, weak ref holds block)");
            } else {
                cr_puts(b, "ALIVE");
            }
            if (hdr.weakFlags & CXY_CR_F_SHARED)
                cr_puts(b, " [SHARED]");
            if (hdr.weakFlags & CXY_CR_F_LEGACY)
                cr_puts(b, " [LEGACY]");
            cr_putc(b, '\n');
        }
        cr_print_trace_site(b, (const void *)hdrAddr, prefix);
        return 1;
    }
    return 0;
}

static int cr_check_stack_overflow(__CxyCrBuf *b, uintptr_t faultAddr, uintptr_t sp)
{
    uintptr_t stackLow = 0;
    uintptr_t stackHigh = 0;
#if defined(__APPLE__)
    void *top = pthread_get_stackaddr_np(pthread_self());
    size_t sz = pthread_get_stacksize_np(pthread_self());
    if (top && sz > 0) {
        stackHigh = (uintptr_t)top;
        stackLow = stackHigh - (uintptr_t)sz;
    }
#else
    if (pthread_equal(pthread_self(), __cxy_cr_main_thread)) {
        stackLow = __cxy_cr_main_stack_low;
        stackHigh = __cxy_cr_main_stack_high;
    }
#endif
    if (stackLow == 0 || stackHigh == 0)
        return 0;

    int hitGuard = (faultAddr < stackLow && (stackLow - faultAddr) <= 65536U) ||
                   (faultAddr >= stackLow && (faultAddr - stackLow) <= 4096U &&
                    sp != 0 && sp <= stackLow + 4096U);
    if (!hitGuard)
        return 0;

    cr_puts(b, "  diagnosis  : STACK OVERFLOW (");
    if (faultAddr < stackLow) {
        cr_puts(b, "hit guard page ");
        cr_put_u64(b, (uint64_t)(stackLow - faultAddr));
        cr_puts(b, " bytes below thread stack [");
    } else {
        cr_puts(b, "exhausted thread stack [");
    }
    cr_put_ptr(b, (const void *)stackLow);
    cr_puts(b, "..");
    cr_put_ptr(b, (const void *)stackHigh);
    cr_puts(b, "])\n");
    return 1;
}

static void cr_analyze_fault_addr(__CxyCrBuf *b, uintptr_t faultAddr, uintptr_t sp)
{
    /* 1. Stack overflow */
    if (cr_check_stack_overflow(b, faultAddr, sp))
        return;

    /* 2. Null or low-offset dereference */
    if (faultAddr == 0) {
        cr_puts(b, "  diagnosis  : NULL POINTER DEREFERENCE\n");
        return;
    }
    if (faultAddr < 0x10000U) {
        cr_puts(b, "  diagnosis  : NULL POINTER DEREFERENCE (offset +");
        cr_put_hex(b, faultAddr, 1);
        cr_puts(b, " / +");
        cr_put_u64(b, faultAddr);
        cr_puts(b, " bytes from NULL, or small integer/tag used as pointer)\n");
        return;
    }

    /* 3. Poisoned pointer dereference (0xDD payload poison from __mm_poison_payload)
     * Include 56-bit TBI-masked arm64 forms (0x00DDDDDDDDDDDDDD) as well as full 64-bit. */
    uint64_t dd64 = 0xDDDDDDDDDDDDDDDDULL;
    uint64_t dd56 = 0x00DDDDDDDDDDDDDDULL;
    uint64_t dd32 = 0xDDDDDDDDULL;
    if ((uint64_t)(faultAddr - dd64) < 0x10000ULL ||
        (uint64_t)(faultAddr - dd56) < 0x10000ULL) {
        uint64_t off = ((uint64_t)(faultAddr - dd64) < 0x10000ULL)
                           ? (uint64_t)(faultAddr - dd64)
                           : (uint64_t)(faultAddr - dd56);
        cr_puts(b, "  diagnosis  : USE-AFTER-FREE (dereferenced 0xDD-poisoned pointer from destroyed Cxy object");
        if (off > 0) {
            cr_puts(b, ", field offset +");
            cr_put_hex(b, off, 1);
        }
        cr_puts(b, ")\n");
        return;
    }
    if ((faultAddr & 0xFFFFFFFF00000000ULL) == 0xDDDDDDDD00000000ULL ||
        (faultAddr & 0x00FFFFFF00000000ULL) == 0x00DDDDDD00000000ULL ||
        ((faultAddr >> 32) == 0 && (uint64_t)(faultAddr - dd32) < 0x10000ULL)) {
        cr_puts(b, "  diagnosis  : USE-AFTER-FREE (dereferenced 0xDD-poisoned pointer from destroyed Cxy object)\n");
        return;
    }
    if ((uint64_t)(faultAddr - 0xDEADDEADULL) < 0x10000ULL ||
        (faultAddr & 0xFFFFFFFF00000000ULL) == 0xDEADDEAD00000000ULL) {
        cr_puts(b, "  diagnosis  : USE-AFTER-FREE (dereferenced 0xDEADDEAD freed Cxy object marker)\n");
        return;
    }
    if ((uint64_t)(faultAddr - 0x5555555555555555ULL) < 0x10000ULL ||
        (uint64_t)(faultAddr - 0x0055555555555555ULL) < 0x10000ULL ||
        (uint64_t)(faultAddr - 0xAAAAAAAAAAAAAAAAULL) < 0x10000ULL ||
        (uint64_t)(faultAddr - 0x00AAAAAAAAAAAAAAULL) < 0x10000ULL) {
        cr_puts(b, "  diagnosis  : USE-AFTER-FREE / UNINITIALIZED MEMORY (dereferenced allocator poison pattern)\n");
        return;
    }

    /* 4. Quarantine ring exact / near-miss lookup */
    if (cr_check_quarantine(b, faultAddr))
        return;

    /* 5. Live / zombie / dead Cxy object header probe */
    if (cr_probe_cxy_object(b, faultAddr, 0))
        return;
}

/* ------------------------------------------- stack trace & symbolization */

static void cr_print_frame(__CxyCrBuf *b, int idx, const void *addr, int isReturnAddr, int repeatCount)
{
    /* For return addresses (non-faulting frames), subtract 1 so a noreturn call at the
     * very end of a function resolves to the caller rather than the adjacent next function. */
    const void *lookupAddr = (isReturnAddr && (uintptr_t)addr > 0)
                                 ? (const void *)((uintptr_t)addr - 1U)
                                 : addr;
    Dl_info dli;
    int hasDl = dladdr(lookupAddr, &dli);
    const __CxyCrashSymEntry *sym = cr_lookup_sym(lookupAddr, hasDl ? &dli : NULL);

    cr_puts(b, "  #");
    if (idx < 10)
        cr_putc(b, ' ');
    cr_put_u64(b, (uint64_t)idx);
    cr_puts(b, "  ");
    cr_put_ptr(b, addr);
    cr_puts(b, "  ");

    if (sym) {
        cr_puts(b, sym->name ? sym->name : (sym->cName ? sym->cName : "<fn>"));
        uintptr_t off = (uintptr_t)lookupAddr - (uintptr_t)sym->addr;
        cr_puts(b, " (+");
        cr_put_hex(b, (uint64_t)off, 1);
        cr_putc(b, ')');
        if (sym->file && sym->file[0]) {
            cr_puts(b, "  at ");
            cr_puts(b, sym->file);
            if (sym->line > 0) {
                cr_putc(b, ':');
                cr_put_u64(b, sym->line);
            }
        }
    } else if (hasDl && dli.dli_sname) {
        cr_puts(b, dli.dli_sname);
        if (dli.dli_saddr && (uintptr_t)lookupAddr >= (uintptr_t)dli.dli_saddr) {
            cr_puts(b, " (+");
            cr_put_hex(b, (uint64_t)((uintptr_t)lookupAddr - (uintptr_t)dli.dli_saddr), 1);
            cr_putc(b, ')');
        }
        if (dli.dli_fname) {
            cr_puts(b, "  (");
            cr_puts(b, cr_basename(dli.dli_fname));
            cr_putc(b, ')');
        }
    } else if (hasDl && dli.dli_fname) {
        cr_puts(b, "<unknown>  (");
        cr_puts(b, cr_basename(dli.dli_fname));
        if (dli.dli_fbase && (uintptr_t)lookupAddr >= (uintptr_t)dli.dli_fbase) {
            cr_puts(b, " +");
            cr_put_hex(b, (uint64_t)((uintptr_t)lookupAddr - (uintptr_t)dli.dli_fbase), 1);
        }
        cr_putc(b, ')');
    } else {
        cr_puts(b, "<unknown>");
    }
    if (repeatCount > 1) {
        cr_puts(b, "  (repeated ");
        cr_put_u64(b, (uint64_t)repeatCount);
        cr_puts(b, " times)");
    }
    cr_putc(b, '\n');
}

static void cr_print_symbolize_hint(__CxyCrBuf *b, void *const *frames, int count)
{
    const char *exePath = NULL;
    const void *exeBase = NULL;
    void *exeAddrs[12];
    int nExe = 0;

    for (int i = 0; i < count && nExe < 12; i++) {
        Dl_info dli;
        if (!dladdr(frames[i], &dli) || !dli.dli_fname || !dli.dli_fbase)
            continue;
        if (!exePath) {
            /* Pick the first frame whose image looks like the executable (not libc/libsystem/dyld). */
            const char *base = cr_basename(dli.dli_fname);
            if (strncmp(base, "libsystem", 9) == 0 ||
                strncmp(base, "libc.", 5) == 0 ||
                strncmp(base, "libcxy-rt", 9) == 0 ||
                strncmp(base, "dyld", 4) == 0)
                continue;
            exePath = dli.dli_fname;
            exeBase = dli.dli_fbase;
        }
        if (dli.dli_fbase == exeBase) {
            int dup = 0;
            for (int j = 0; j < nExe; j++) {
                if (exeAddrs[j] == frames[i]) { dup = 1; break; }
            }
            if (!dup)
                exeAddrs[nExe++] = frames[i];
        }
    }

    if (!exePath || nExe == 0)
        return;

#if defined(__APPLE__)
    cr_puts(b, "  symbolize  : atos -o ");
    cr_puts(b, exePath);
    cr_puts(b, " -l ");
    cr_put_ptr(b, exeBase);
    for (int i = 0; i < nExe; i++) {
        cr_putc(b, ' ');
        cr_put_ptr(b, exeAddrs[i]);
    }
    cr_putc(b, '\n');
#elif defined(__linux__)
    cr_puts(b, "  symbolize  : addr2line -e ");
    cr_puts(b, exePath);
    cr_puts(b, " -f -C");
    for (int i = 0; i < nExe; i++) {
        cr_putc(b, ' ');
        cr_put_hex(b, (uint64_t)((uintptr_t)exeAddrs[i] - (uintptr_t)exeBase), 1);
    }
    cr_putc(b, '\n');
#endif

    /* Optional inline symbolization when explicitly requested via CXY_CRASH_SYMBOLIZE=1 */
    if (__cxy_cr_symbolize) {
        cr_flush(b);
#if defined(__APPLE__)
        char baseStr[32];
        char addrStrs[12][32];
        char *argv[20];
        int argc = 0;
        static const char HEX[] = "0123456789abcdef";
        /* Format hex pointers on stack without snprintf */
        uint64_t bv = (uint64_t)(uintptr_t)exeBase;
        baseStr[0] = '0'; baseStr[1] = 'x';
        for (int k = 15; k >= 0; k--) { baseStr[2 + k] = HEX[bv & 0xFU]; bv >>= 4; }
        baseStr[18] = '\0';

        argv[argc++] = (char *)"atos";
        argv[argc++] = (char *)"-o";
        argv[argc++] = (char *)exePath;
        argv[argc++] = (char *)"-l";
        argv[argc++] = baseStr;
        for (int i = 0; i < nExe; i++) {
            uint64_t av = (uint64_t)(uintptr_t)exeAddrs[i];
            addrStrs[i][0] = '0'; addrStrs[i][1] = 'x';
            for (int k = 15; k >= 0; k--) { addrStrs[i][2 + k] = HEX[av & 0xFU]; av >>= 4; }
            addrStrs[i][18] = '\0';
            argv[argc++] = addrStrs[i];
        }
        argv[argc] = NULL;
        cr_puts(b, "Exact lines (atos):\n");
        cr_flush(b);
        pid_t pid = fork();
        if (pid == 0) {
            dup2(2, 1);
            execvp("atos", argv);
            _exit(127);
        } else if (pid > 0) {
            int st = 0;
            (void)waitpid(pid, &st, 0);
        }
#endif
    }
}

static void cr_print_backtrace_impl(__CxyCrBuf *b, int skip, const void *faultPc)
{
    void *frames[CXY_CR_MAX_FRAMES];
#if CXY_HAVE_EXECINFO
    int n = backtrace(frames, CXY_CR_MAX_FRAMES);
#else
    int n = 0;
    if (faultPc) {
        frames[n++] = (void *)faultPc;
    }
    skip = 0;
#endif
    if (skip < 0)
        skip = 0;
    if (skip > n)
        skip = n;

    cr_puts(b, "Stack trace:\n");
    int outIdx = 0;
    void *shown[CXY_CR_MAX_FRAMES];
    int nShown = 0;

    /* On signal faults, ensure the exact faulting PC appears even if leaf frame was omitted. */
    if (faultPc != NULL) {
        int found = 0;
        int checkLimit = skip + 4 < n ? skip + 4 : n;
        for (int i = skip; i < checkLimit; i++) {
            if (frames[i] == faultPc) {
                found = 1;
                break;
            }
        }
        if (!found) {
            cr_print_frame(b, outIdx++, faultPc, 0, 1);
            if (nShown < CXY_CR_MAX_FRAMES)
                shown[nShown++] = (void *)faultPc;
        }
    }

    int start = skip;
    /* Skip signal trampoline / crash handler / internal runtime wrapper frames cleanly. */
    while (start < n) {
        const void *probe = ((uintptr_t)frames[start] > 0)
                                ? (const void *)((uintptr_t)frames[start] - 1U)
                                : frames[start];
        Dl_info dli;
        if (dladdr(probe, &dli) && dli.dli_sname) {
            if (cr_streq(dli.dli_sname, "__cxy_crash_signal_handler") ||
                cr_streq(dli.dli_sname, "__cxy_crash_notify_panic") ||
                cr_streq(dli.dli_sname, "__cxy_crash_print_backtrace") ||
                cr_streq(dli.dli_sname, "__cxy_panic") ||
                cr_streq(dli.dli_sname, "__cxy_assert_abort") ||
                cr_streq(dli.dli_sname, "__cxy_panic_mem") ||
                cr_streq(dli.dli_sname, "__cxy_panic_oom") ||
                cr_streq(dli.dli_sname, "rt_panic_oom") ||
                cr_streq(dli.dli_sname, "__mm_dangling") ||
                cr_streq(dli.dli_sname, "__mm_fault") ||
                cr_streq(dli.dli_sname, "rt_mm_fault") ||
                cr_streq(dli.dli_sname, "__mm_check_live") ||
                cr_streq(dli.dli_sname, "__mm_retain") ||
                cr_streq(dli.dli_sname, "__mm_release") ||
                cr_streq(dli.dli_sname, "__mm_weak_retain") ||
                cr_streq(dli.dli_sname, "__mm_weak_release") ||
                cr_streq(dli.dli_sname, "__mm_upgrade") ||
                cr_streq(dli.dli_sname, "__smart_ptr_get") ||
                cr_streq(dli.dli_sname, "__smart_ptr_drop") ||
                cr_streq(dli.dli_sname, "_sigtramp")) {
                start++;
                continue;
            }
        }
        break;
    }

    int i = start;
    while (i < n) {
        void *cur = frames[i];
        int isExactFaultPc = (faultPc != NULL && cur == faultPc && outIdx == 0);
        int rep = 1;
        while (i + rep < n && frames[i + rep] == cur)
            rep++;
        cr_print_frame(b, outIdx++, cur, isExactFaultPc ? 0 : 1, rep);
        if (nShown < CXY_CR_MAX_FRAMES)
            shown[nShown++] = isExactFaultPc
                                  ? cur
                                  : ((uintptr_t)cur > 0 ? (void *)((uintptr_t)cur - 1U) : cur);
        i += rep;
    }

    cr_print_symbolize_hint(b, shown, nShown);
}

/* ------------------------------------------- signal descriptions & ucontext */

static const char *cr_signal_name(int sig)
{
    switch (sig) {
        case SIGSEGV: return "SIGSEGV";
        case SIGBUS:  return "SIGBUS";
        case SIGABRT: return "SIGABRT";
        case SIGILL:  return "SIGILL";
        case SIGFPE:  return "SIGFPE";
        default:      return "SIGNAL";
    }
}

static const char *cr_signal_code_desc(int sig, int code)
{
    if (sig == SIGSEGV) {
        if (code == SEGV_MAPERR) return "SEGV_MAPERR - address not mapped to object";
        if (code == SEGV_ACCERR) return "SEGV_ACCERR - invalid permissions for mapped object";
    } else if (sig == SIGBUS) {
        if (code == BUS_ADRALN) return "BUS_ADRALN - invalid address alignment";
        if (code == BUS_ADRERR) return "BUS_ADRERR - nonexistent physical address";
        if (code == BUS_OBJERR) return "BUS_OBJERR - object-specific hardware error";
    } else if (sig == SIGFPE) {
        if (code == FPE_INTDIV) return "FPE_INTDIV - integer divide by zero";
        if (code == FPE_INTOVF) return "FPE_INTOVF - integer overflow";
    } else if (sig == SIGILL) {
        if (code == ILL_ILLOPC) return "ILL_ILLOPC - illegal opcode";
        if (code == ILL_ILLTRP) return "ILL_ILLTRP - illegal trap";
    }
    return NULL;
}

static void cr_extract_pc_sp(const void *ucontextPtr, const void **outPc, uintptr_t *outSp)
{
    *outPc = NULL;
    *outSp = 0;
    if (!ucontextPtr)
        return;
    const ucontext_t *uc = (const ucontext_t *)ucontextPtr;
#if defined(__APPLE__) && defined(__aarch64__)
    if (uc->uc_mcontext) {
        *outPc = (const void *)(uintptr_t)uc->uc_mcontext->__ss.__pc;
        *outSp = (uintptr_t)uc->uc_mcontext->__ss.__sp;
    }
#elif defined(__APPLE__) && defined(__x86_64__)
    if (uc->uc_mcontext) {
        *outPc = (const void *)(uintptr_t)uc->uc_mcontext->__ss.__rip;
        *outSp = (uintptr_t)uc->uc_mcontext->__ss.__rsp;
    }
#elif defined(__linux__) && defined(__aarch64__)
    *outPc = (const void *)(uintptr_t)uc->uc_mcontext.pc;
    *outSp = (uintptr_t)uc->uc_mcontext.sp;
#elif defined(__linux__) && defined(__x86_64__)
    *outPc = (const void *)(uintptr_t)uc->uc_mcontext.gregs[REG_RIP];
    *outSp = (uintptr_t)uc->uc_mcontext.gregs[REG_RSP];
#else
    (void)uc;
#endif
}

/* ------------------------------------------- signal handler entry point */

static void __cxy_crash_signal_handler(int sig, siginfo_t *info, void *ucontext)
{
    /* If panic!/assert!/__cxy_panic_mem already printed report+backtrace before abort(),
     * restore default SIGABRT immediately so exit code 134 / core dump work cleanly. */
    if (sig == SIGABRT && __atomic_load_n(&__cxy_cr_handled_panic, __ATOMIC_ACQUIRE)) {
        signal(SIGABRT, SIG_DFL);
        raise(SIGABRT);
        _exit(128 + SIGABRT);
    }

    if (__atomic_exchange_n(&__cxy_cr_in_handler, 1, __ATOMIC_ACQ_REL) != 0) {
        _exit(128 + sig);
    }

    /* Async-signal-safe watchdog: guarantee termination even if a crash occurred
     * while holding an internal loader/unwind lock. */
    (void)alarm(5);

    const void *faultPc = NULL;
    uintptr_t sp = 0;
    cr_extract_pc_sp(ucontext, &faultPc, &sp);

    __CxyCrBuf b;
    b.len = 0;
    cr_puts(&b, "\n================================================================================\n");
    cr_puts(&b, "CXY CRASH: ");
    cr_puts(&b, cr_signal_name(sig));
    const char *desc = info ? cr_signal_code_desc(sig, info->si_code) : NULL;
    if (desc) {
        cr_puts(&b, " (");
        cr_puts(&b, desc);
        cr_putc(&b, ')');
    }
    cr_putc(&b, '\n');

    if (info && (sig == SIGSEGV || sig == SIGBUS || sig == SIGILL || sig == SIGFPE)) {
        cr_puts(&b, "  fault addr : ");
        cr_put_ptr(&b, info->si_addr);
        cr_putc(&b, '\n');
    }

    if (faultPc) {
        Dl_info dli;
        int hasDl = dladdr(faultPc, &dli);
        const __CxyCrashSymEntry *sym = cr_lookup_sym(faultPc, hasDl ? &dli : NULL);
        cr_puts(&b, "  pc         : ");
        cr_put_ptr(&b, faultPc);
        if (sym && sym->name) {
            cr_puts(&b, "  (");
            cr_puts(&b, sym->name);
            cr_puts(&b, " +");
            cr_put_hex(&b, (uint64_t)((uintptr_t)faultPc - (uintptr_t)sym->addr), 1);
            cr_putc(&b, ')');
        } else if (hasDl && dli.dli_sname) {
            cr_puts(&b, "  (");
            cr_puts(&b, dli.dli_sname);
            cr_putc(&b, ')');
        }
        cr_putc(&b, '\n');
    }

    if (info && (sig == SIGSEGV || sig == SIGBUS)) {
        cr_analyze_fault_addr(&b, (uintptr_t)info->si_addr, sp);
    }

    cr_print_backtrace_impl(&b, 1, faultPc);
    cr_puts(&b, "================================================================================\n");
    cr_flush(&b);

    /* Cancel watchdog, restore default disposition and re-raise so exit status (128+sig) & debuggers work. */
    (void)alarm(0);
    signal(sig, SIG_DFL);
    raise(sig);
    _exit(128 + sig);
}

/* ------------------------------------------- public runtime bridge API */

CXY_CRASH_EXPORT void __cxy_crash_register_mm(void *const *quarantine,
                                              uint32_t quarantineSlots,
                                              uint32_t tracePrefix,
                                              void (*traceDump)(void *ptr))
{
    __cxy_cr_mm.quarantineSlots = quarantineSlots;
    __cxy_cr_mm.tracePrefix = tracePrefix;
    __cxy_cr_mm.traceDump = traceDump;
    __atomic_store_n(&__cxy_cr_mm.quarantine, quarantine, __ATOMIC_RELEASE);
}

CXY_CRASH_EXPORT void __cxy_crash_register_symtab(const void *syms,
                                                  uint32_t symCount,
                                                  const void *types,
                                                  uint32_t typeCount)
{
    uint32_t idx = __atomic_load_n(&__cxy_cr_symtab_len, __ATOMIC_RELAXED);
    if (idx >= CXY_CR_MAX_SYMTABS)
        return;
    const __CxyCrashSymEntry *s = (const __CxyCrashSymEntry *)syms;
    const void *imgBase = NULL;
    if (s && symCount > 0 && s[0].addr) {
        Dl_info dli;
        if (dladdr(s[0].addr, &dli))
            imgBase = dli.dli_fbase;
    }
    __cxy_cr_symtabs[idx].syms = s;
    __cxy_cr_symtabs[idx].symCount = symCount;
    __cxy_cr_symtabs[idx].types = (const __CxyCrashTypeEntry *)types;
    __cxy_cr_symtabs[idx].typeCount = typeCount;
    __cxy_cr_symtabs[idx].imageBase = imgBase;
    __atomic_store_n(&__cxy_cr_symtab_len, idx + 1, __ATOMIC_RELEASE);
}

CXY_CRASH_EXPORT void __cxy_crash_notify_panic(const char *kind,
                                               const char *msg,
                                               const char *file,
                                               uint64_t line,
                                               uint64_t col,
                                               const void *ptr)
{
    (void)kind;
    (void)msg;
    (void)file;
    (void)line;
    (void)col;
    __atomic_store_n(&__cxy_cr_handled_panic, 1, __ATOMIC_RELEASE);
    if (__atomic_exchange_n(&__cxy_cr_in_handler, 1, __ATOMIC_ACQ_REL) != 0)
        return;

    __CxyCrBuf b;
    b.len = 0;
    if (ptr != NULL) {
        uintptr_t addr = (uintptr_t)ptr;
        if (!cr_check_quarantine(&b, addr)) {
            if (!cr_probe_cxy_object(&b, addr, 1))
                cr_analyze_fault_addr(&b, addr, 0);
        }
    }
    cr_print_backtrace_impl(&b, 1, NULL);
    cr_flush(&b);
}

CXY_CRASH_EXPORT void __cxy_crash_print_backtrace(int skip)
{
    __CxyCrBuf b;
    b.len = 0;
    cr_print_backtrace_impl(&b, skip + 1, NULL);
    cr_flush(&b);
}

/* ------------------------------------------- startup installation */

__attribute__((constructor)) static void __cxy_crash_init(void)
{
    const char *env = getenv("CXY_CRASH_HANDLER");
    if (env && (env[0] == '0' || strcmp(env, "false") == 0 || strcmp(env, "off") == 0))
        return;

    const char *symEnv = getenv("CXY_CRASH_SYMBOLIZE");
    if (symEnv && (symEnv[0] == '1' || strcmp(symEnv, "true") == 0))
        __cxy_cr_symbolize = 1;

    __cxy_cr_main_thread = pthread_self();
#if defined(__APPLE__)
    void *top = pthread_get_stackaddr_np(__cxy_cr_main_thread);
    size_t sz = pthread_get_stacksize_np(__cxy_cr_main_thread);
    if (top && sz > 0) {
        __cxy_cr_main_stack_high = (uintptr_t)top;
        __cxy_cr_main_stack_low = __cxy_cr_main_stack_high - (uintptr_t)sz;
    }
#elif defined(__linux__)
    pthread_attr_t attr;
    if (pthread_getattr_np(__cxy_cr_main_thread, &attr) == 0) {
        void *low = NULL;
        size_t sz = 0;
        if (pthread_attr_getstack(&attr, &low, &sz) == 0 && low && sz > 0) {
            __cxy_cr_main_stack_low = (uintptr_t)low;
            __cxy_cr_main_stack_high = __cxy_cr_main_stack_low + (uintptr_t)sz;
        }
        pthread_attr_destroy(&attr);
    }
#endif

#if CXY_HAVE_EXECINFO
    /* Pre-warm libunwind / backtrace() outside signal context so it never dlopens on crash. */
    void *warm[4];
    (void)backtrace(warm, 4);
#endif

    /* Install alternate signal stack so stack overflows can still run our handler. */
    stack_t ss;
    ss.ss_sp = __cxy_cr_altstack;
    ss.ss_size = sizeof(__cxy_cr_altstack);
    ss.ss_flags = 0;
    (void)sigaltstack(&ss, NULL);

    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_sigaction = __cxy_crash_signal_handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_SIGINFO | SA_ONSTACK;

    static const int sigs[] = { SIGSEGV, SIGBUS, SIGABRT, SIGILL, SIGFPE };
    for (size_t i = 0; i < sizeof(sigs) / sizeof(sigs[0]); i++) {
        (void)sigaction(sigs[i], &sa, NULL);
    }
}
