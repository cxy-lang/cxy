/* Shared Cxy runtime library (`libcxy-rt` / `libcxy-rt-trace`).
 *
 * Build normal runtime:
 *   cc -O2 -shared -fPIC -Wall -Wextra src/runtime/cxy_rt.c \
 *      -Wl,-install_name,@rpath/libcxy-rt.dylib -o .cxy/build/libcxy-rt.dylib
 *
 * Build memory-traced runtime:
 *   cc -O2 -g -shared -fPIC -DENABLE_MEMORY_TRACE -Wall -Wextra src/runtime/cxy_rt.c \
 *      -Wl,-force_load,/path/to/libcxy-trace.a -Wl,-undefined,dynamic_lookup \
 *      -Wl,-install_name,@rpath/libcxy-rt-trace.dylib -o .cxy/build/libcxy-rt-trace.dylib
 *
 * Both libraries export the exact same C ABI so host executables and `dlopen`'d
 * plugins share one RC allocator, one quarantine ring, one fini registry, and
 * (in trace builds) one unified memory trace registry.
 */

#if defined(__linux__) && !defined(_GNU_SOURCE)
#define _GNU_SOURCE
#endif
#if defined(__APPLE__) && !defined(_DARWIN_C_SOURCE)
#define _DARWIN_C_SOURCE
#endif
#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>

/* Match prologue.h's `typedef int bool;` ABI exactly */
typedef int cxy_bool;
#define cxy_true 1
#define cxy_false 0

#if defined(__GNUC__) || defined(__clang__)
#define CXY_RT_EXPORT __attribute__((visibility("default")))
#define CXY_LIKELY(x) __builtin_expect(!!(x), 1)
#define CXY_UNLIKELY(x) __builtin_expect(!!(x), 0)
#else
#define CXY_RT_EXPORT
#define CXY_LIKELY(x) (x)
#define CXY_UNLIKELY(x) (x)
#endif

typedef void *sptr;
typedef void (*sptr_dctor)(sptr);

typedef struct __TypeInfo __TypeInfo;
typedef struct __Site __Site;

struct __TypeInfo {
    const char *name;
    uint64_t size;
    uint32_t align, kind;
    void (*deinit)(void *obj);
    void (*dropFields)(void *obj);
    void (*visit)(void *obj, void *visitor);
    uint32_t index;
};

struct __Site {
    const char *file;
    uint32_t line, column;
    const char *function;
    uint32_t index;
};

typedef struct __attribute__((aligned(16))) __ObjHeader {
    uint32_t strong;
    uint32_t weakFlags;
    union {
        const __TypeInfo *type;
        sptr_dctor legacyDtor;
    };
} __ObjHeader;

#define __MM_F_DYING 0x01U
#define __MM_F_CONSTRUCTED 0x02U
#define __MM_F_SHARED 0x04U
#define __MM_F_LEGACY 0x08U
#define __MM_CANARY 0x60U
#define __MM_CANARY_MASK 0xF0U
#define __MM_DEAD 0xDEADDEADU

#define __MM_RC_LIMIT 0x40000000U
#define __MM_RC_SATURATED 0xC0000000U

#define __MM_FAULT_OVERFLOW 1
#define __MM_FAULT_UNDERFLOW 2
#define __MM_FAULT_RETAIN_DYING 3
#define __MM_FAULT_DANGLING_REF 4
#define __MM_FAULT_WEAK_OVERFLOW 5
#define __MM_FAULT_WEAK_UNDERFLOW 6

#define __MM_WEAK_SHIFT 8
#define __MM_WEAK_ONE (1U << __MM_WEAK_SHIFT)
#define __MM_WEAK_MAX 0xFFFFFFU
#define __MM_WEAK_LIMIT 0x400000U
#define __MM_WEAK_SATURATED 0xC00000U
#define __MM_FLAG_MASK 0xFFU

_Static_assert(sizeof(__ObjHeader) == 16, "object header must stay 16 bytes");
_Static_assert(__builtin_offsetof(__ObjHeader, strong) == 0, "strong offset");
_Static_assert(__builtin_offsetof(__ObjHeader, weakFlags) == 4, "weakFlags offset");
_Static_assert(__builtin_offsetof(__ObjHeader, type) == 8, "type offset");
_Static_assert(_Alignof(__ObjHeader) == 16, "object header must be 16-byte aligned");

#define __MM_HEADER(obj) ((__ObjHeader *)((char *)(obj) - sizeof(__ObjHeader)))

/* ----------------------------------------------------------- trace hooks */

#if defined(ENABLE_MEMORY_TRACE)

struct __TraceList;

typedef struct __attribute__((aligned(16))) __TraceHeader {
    const __Site *site;
    uint64_t birthTick;
    struct __TraceHeader *prev, *next;
    struct __TraceList *list;
    uint64_t size;
    uint32_t kind;
    uint32_t reserved;
    uint64_t stackId;
} __TraceHeader;

_Static_assert(sizeof(__TraceHeader) == 64, "trace header must stay 64 bytes");
_Static_assert(_Alignof(__TraceHeader) == 16, "trace header must be 16-byte aligned");

#define __MM_PREFIX 64
#define __MM_KIND_OBJECT 0
#define __MM_KIND_BUFFER 1
#define __MM_KIND_ZOMBIE 2
#define __MM_TRACE(h) ((__TraceHeader *)((char *)(h) - sizeof(__TraceHeader)))

extern void __cxy_mem_trace_start(void);
extern void __cxy_mem_trace_register(__TraceHeader *th);
extern void __cxy_mem_trace_unregister(__TraceHeader *th);
extern void __cxy_mem_trace_zombie(__TraceHeader *th);
extern void __cxy_mem_trace_event(void *ptr, const char *op, uint32_t refs, const char *path, uint64_t line);
extern void __cxy_mem_trace_dump(void *ptr);
extern void __cxy_mem_trace_report(void);
extern void __cxy_mem_trace_count(uint32_t type, uint32_t site, uint64_t bytes);
extern void __cxy_mem_trace_type_free(uint32_t type);

static inline void rt_trace_alloc(void *base, uint64_t size, const __Site *site)
{
    __TraceHeader *th = (__TraceHeader *)base;
    memset(th, 0, sizeof(__TraceHeader));
    th->site = site;
    th->size = size;
    th->kind = __MM_KIND_OBJECT;
    __cxy_mem_trace_register(th);
}

static inline void rt_trace_destroy(__ObjHeader *h)
{
    uint32_t wf = __atomic_load_n(&h->weakFlags, __ATOMIC_RELAXED);
    if (!(wf & __MM_F_LEGACY) && h->type != NULL && h->type->index != 0xFFFFFFFFU)
        __cxy_mem_trace_type_free(h->type->index);
}

static inline void rt_trace_zombie(__ObjHeader *h)
{
    __cxy_mem_trace_zombie(__MM_TRACE(h));
}

static inline void rt_trace_free(__ObjHeader *h)
{
    __cxy_mem_trace_unregister(__MM_TRACE(h));
}

static inline void rt_trace_dump(void *ptr)
{
    __cxy_mem_trace_dump(ptr);
}

static inline void rt_trace_report(void)
{
    __cxy_mem_trace_report();
}

#else /* !ENABLE_MEMORY_TRACE */

#define __MM_PREFIX 0
static inline void rt_trace_alloc(void *base, uint64_t size, const __Site *site) { (void)base; (void)size; (void)site; }
static inline void rt_trace_destroy(__ObjHeader *h) { (void)h; }
static inline void rt_trace_zombie(__ObjHeader *h) { (void)h; }
static inline void rt_trace_free(__ObjHeader *h) { (void)h; }
static inline void rt_trace_dump(void *ptr) { (void)ptr; }
static inline void rt_trace_report(void) {}

#endif /* ENABLE_MEMORY_TRACE */

/* ----------------------------------------------------- runtime metadata */

CXY_RT_EXPORT uint32_t __cxy_rt_version(void)
{
    return 1U;
}

CXY_RT_EXPORT cxy_bool __cxy_rt_is_traced(void)
{
#if defined(ENABLE_MEMORY_TRACE)
    return cxy_true;
#else
    return cxy_false;
#endif
}

CXY_RT_EXPORT void __cxy_start_runtime(void)
{
#if defined(ENABLE_MEMORY_TRACE)
    __cxy_mem_trace_start();
#endif
}

CXY_RT_EXPORT uint32_t __cxy_mem_header_refs(void *ptr)
{
    return ptr ? __atomic_load_n(&__MM_HEADER(ptr)->strong, __ATOMIC_RELAXED) : 0;
}

/* ----------------------------------------------------- finalizer registry */

#define __CXY_MAX_FINIS 1024
static pthread_mutex_t __cxy_fini_mutex = PTHREAD_MUTEX_INITIALIZER;
static void (*__cxy_thread_finis[__CXY_MAX_FINIS])(void);
static unsigned __cxy_thread_fini_count = 0;

static void (*__cxy_process_finis[__CXY_MAX_FINIS])(void);
static unsigned __cxy_process_fini_count = 0;

static void rt_write_stderr(const char *s, size_t n)
{
    ssize_t r = write(2, s, n);
    (void)r;
}

CXY_RT_EXPORT void __cxy_register_thread_fini(void (*fn)(void))
{
    if (fn == NULL)
        return;
    pthread_mutex_lock(&__cxy_fini_mutex);
    if (__cxy_thread_fini_count >= __CXY_MAX_FINIS) {
        pthread_mutex_unlock(&__cxy_fini_mutex);
        rt_write_stderr("cxy: too many thread finalizers\n", 32);
        abort();
    }
    __cxy_thread_finis[__cxy_thread_fini_count++] = fn;
    pthread_mutex_unlock(&__cxy_fini_mutex);
}

CXY_RT_EXPORT void __cxy_run_thread_finis(void)
{
    void (*snapshot[__CXY_MAX_FINIS])(void);
    unsigned count;
    pthread_mutex_lock(&__cxy_fini_mutex);
    count = __cxy_thread_fini_count;
    if (count > 0)
        memcpy(snapshot, __cxy_thread_finis, count * sizeof(snapshot[0]));
    pthread_mutex_unlock(&__cxy_fini_mutex);
    for (unsigned i = count; i > 0; i--)
        snapshot[i - 1]();
}

CXY_RT_EXPORT void __cxy_register_process_fini(void (*fn)(void))
{
    if (fn == NULL)
        return;
    pthread_mutex_lock(&__cxy_fini_mutex);
    if (__cxy_process_fini_count >= __CXY_MAX_FINIS) {
        pthread_mutex_unlock(&__cxy_fini_mutex);
        rt_write_stderr("cxy: too many module finalizers\n", 32);
        abort();
    }
    __cxy_process_finis[__cxy_process_fini_count++] = fn;
    pthread_mutex_unlock(&__cxy_fini_mutex);
}

__attribute__((destructor)) static void __cxy_shutdown(void)
{
    __cxy_run_thread_finis();
    void (*snapshot[__CXY_MAX_FINIS])(void);
    unsigned count;
    pthread_mutex_lock(&__cxy_fini_mutex);
    count = __cxy_process_fini_count;
    if (count > 0)
        memcpy(snapshot, __cxy_process_finis, count * sizeof(snapshot[0]));
    pthread_mutex_unlock(&__cxy_fini_mutex);
    for (unsigned i = count; i > 0; i--)
        snapshot[i - 1]();
    rt_trace_report();
}

/* ----------------------------------------------------- panic & faults */

#define CXY_CRASH_IN_SHARED_RT 1
#include "crash.c"

CXY_RT_EXPORT void __cxy_panic_mem(sptr ptr, const char *file, uint64_t line, const char *msg)
{
    __ObjHeader *mem = ptr ? __MM_HEADER(ptr) : NULL;
    const char *reason = "Wild Pointer / Corrupted Header";
    if (ptr == NULL) {
        reason = "Null Pointer Dereference";
    } else if (((unsigned long)ptr & 0x0F) != 0) {
        reason = "Misaligned / Interior Pointer (Offset into object)";
    } else if (mem != NULL && __atomic_load_n(&mem->weakFlags, __ATOMIC_RELAXED) == __MM_DEAD) {
        reason = "USE-AFTER-FREE / DOUBLE-DROP (Object already destroyed and freed)";
    } else if (mem != NULL &&
               (__atomic_load_n(&mem->weakFlags, __ATOMIC_RELAXED) & (__MM_CANARY_MASK | __MM_F_DYING)) ==
                   (__MM_CANARY | __MM_F_DYING)) {
        reason = "ZOMBIE OBJECT (Destroyed, held alive by weak reference)";
    }

    const char *safeMsg = msg ? msg : "<null>";
    char buf[256];
    rt_write_stderr("panic: ", 7);
    rt_write_stderr(safeMsg, strlen(safeMsg));
    int len = snprintf(buf, sizeof(buf), " [%s] ptr=%p\n  @ %s:%llu:0\n",
                       reason,
                       ptr,
                       file ? file : "<unknown>",
                       (unsigned long long)line);
    if (len > 0) {
        size_t n = (size_t)len < sizeof(buf) ? (size_t)len : sizeof(buf) - 1;
        rt_write_stderr(buf, n);
    }
    rt_trace_dump(ptr);
    __cxy_crash_notify_panic("memory fault", msg, file, line, 0, ptr);
    abort();
}

static inline void rt_saturate_weak(__ObjHeader *h)
{
    uint32_t cur = __atomic_load_n(&h->weakFlags, __ATOMIC_RELAXED);
    for (;;) {
        uint32_t next = (cur & __MM_FLAG_MASK) | (__MM_WEAK_SATURATED << __MM_WEAK_SHIFT);
        if (cur == next)
            return;
        if (__atomic_compare_exchange_n(
                &h->weakFlags, &cur, next, 1, __ATOMIC_RELAXED, __ATOMIC_RELAXED))
            return;
    }
}

__attribute__((noinline, cold)) static void rt_mm_fault(__ObjHeader *h, int kind)
{
    if (kind == __MM_FAULT_WEAK_OVERFLOW || kind == __MM_FAULT_WEAK_UNDERFLOW)
        rt_saturate_weak(h);
    else if (kind != __MM_FAULT_RETAIN_DYING)
        __atomic_store_n(&h->strong, __MM_RC_SATURATED, __ATOMIC_RELAXED);

    const char *msg = NULL;
#if defined(CXY_RC_STRICT)
    if (kind == __MM_FAULT_OVERFLOW)
        msg = "reference count overflow";
#endif
    if (kind == __MM_FAULT_UNDERFLOW)
        msg = "reference count underflow (object released too many times)";
    else if (kind == __MM_FAULT_WEAK_UNDERFLOW)
        msg = "weak reference count underflow (weak reference released too many times)";
    else if (kind == __MM_FAULT_RETAIN_DYING)
        msg = "retain of an object that is being destroyed";
    if (msg != NULL)
        __cxy_panic_mem((char *)h + sizeof(__ObjHeader), NULL, 0, msg);
}

/* ----------------------------------------------------- freeing */

static inline void *rt_block_raw_ptr(__ObjHeader *h, uint32_t wf)
{
    void *base = (char *)h - __MM_PREFIX;
    if (!(wf & __MM_F_LEGACY) && h->type != NULL && h->type->align > 16)
        return ((void **)base)[-1];
    return base;
}

#if !defined(NDEBUG)
#if defined(__APPLE__)
extern unsigned long malloc_size(const void *ptr);
#define __MM_BLOCK_SIZE(p) malloc_size(p)
#elif defined(__linux__)
extern unsigned long malloc_usable_size(void *ptr);
#define __MM_BLOCK_SIZE(p) malloc_usable_size(p)
#else
#define __MM_BLOCK_SIZE(p) sizeof(__ObjHeader)
#endif

#if defined(__SANITIZE_ADDRESS__)
#define __MM_ASAN 1
#elif defined(__has_feature)
#if __has_feature(address_sanitizer)
#define __MM_ASAN 1
#endif
#endif

#if !defined(__MM_ASAN)
#define __MM_QUARANTINE_SLOTS 128
static void *__mm_quarantine[__MM_QUARANTINE_SLOTS];
static unsigned __mm_quarantine_pos = 0;
#endif

static inline void rt_poison_payload(__ObjHeader *h)
{
    uint32_t wf = __atomic_load_n(&h->weakFlags, __ATOMIC_RELAXED);
    void *raw = rt_block_raw_ptr(h, wf);
    unsigned long total = __MM_BLOCK_SIZE(raw);
    unsigned long used = (unsigned long)((char *)h + sizeof(__ObjHeader) - (char *)raw);
    if (total > used)
        memset((char *)raw + used, 0xDD, total - used);
}
#endif

#if !defined(NDEBUG) && !defined(__MM_ASAN)
__attribute__((constructor)) static void __cxy_rt_crash_register(void)
{
    __cxy_crash_register_mm(__mm_quarantine, __MM_QUARANTINE_SLOTS, __MM_PREFIX, NULL);
}
#else
__attribute__((constructor)) static void __cxy_rt_crash_register(void)
{
    __cxy_crash_register_mm(NULL, 0, __MM_PREFIX, NULL);
}
#endif

static void rt_mm_free_block(__ObjHeader *h)
{
    rt_trace_free(h);
    uint32_t wf = __atomic_load_n(&h->weakFlags, __ATOMIC_RELAXED);
    void *base = (char *)h - __MM_PREFIX;
    void *raw = rt_block_raw_ptr(h, wf);
#if !defined(NDEBUG)
    rt_poison_payload(h);
    __atomic_store_n(&h->weakFlags, __MM_DEAD, __ATOMIC_RELAXED);
#if !defined(__MM_ASAN)
    if (raw == base) {
        unsigned slot = __atomic_fetch_add(&__mm_quarantine_pos, 1, __ATOMIC_RELAXED) %
                        __MM_QUARANTINE_SLOTS;
        raw = __atomic_exchange_n(&__mm_quarantine[slot], base, __ATOMIC_ACQ_REL);
        if (raw == NULL)
            return;
    }
#endif
#endif
    free(raw);
}

static int64_t __cxy_mm_live_count = 0;

CXY_RT_EXPORT uint64_t __cxy_mm_live_objects(void)
{
    int64_t v = __atomic_load_n(&__cxy_mm_live_count, __ATOMIC_ACQUIRE);
    return v > 0 ? (uint64_t)v : 0ULL;
}

static void rt_mm_destroy(__ObjHeader *h, void *obj)
{
    __atomic_fetch_sub(&__cxy_mm_live_count, 1, __ATOMIC_RELEASE);
    uint32_t wf = __atomic_fetch_or(&h->weakFlags, __MM_F_DYING, __ATOMIC_RELEASE);
    if (wf & __MM_F_LEGACY) {
        if (h->legacyDtor != NULL)
            h->legacyDtor(obj);
    } else if (h->type != NULL) {
        if (h->type->deinit != NULL)
            h->type->deinit(obj);
        if (h->type->dropFields != NULL)
            h->type->dropFields(obj);
    }
    rt_trace_destroy(h);
#ifndef NDEBUG
    rt_poison_payload(h);
#endif
    if ((__atomic_load_n(&h->weakFlags, __ATOMIC_RELAXED) >> __MM_WEAK_SHIFT) > 1)
        rt_trace_zombie(h);
    uint32_t old = __atomic_fetch_sub(&h->weakFlags, __MM_WEAK_ONE, __ATOMIC_ACQ_REL);
    uint32_t oldCount = old >> __MM_WEAK_SHIFT;
    if (oldCount == 1)
        rt_mm_free_block(h);
    else if (CXY_UNLIKELY(oldCount > __MM_WEAK_LIMIT))
        rt_saturate_weak(h);
}

/* ----------------------------------------------------- allocation & RC */

static inline void *rt_alloc_block_raw(uint64_t size, uint32_t flags)
{
    const size_t overhead = (size_t)__MM_PREFIX + sizeof(__ObjHeader);
    if (size > (uint64_t)(SIZE_MAX - overhead))
        return NULL;
    char *base = (char *)malloc(overhead + (size_t)size);
    if (base == NULL)
        return NULL;
    __ObjHeader *h = (__ObjHeader *)(base + __MM_PREFIX);
    __atomic_store_n(&h->weakFlags, __MM_CANARY | flags | __MM_WEAK_ONE, __ATOMIC_RELAXED);
    __atomic_store_n(&h->strong, 1, __ATOMIC_RELAXED);
    h->type = NULL;
    __atomic_fetch_add(&__cxy_mm_live_count, 1, __ATOMIC_RELAXED);
    return (char *)h + sizeof(__ObjHeader);
}

CXY_RT_EXPORT void *__mm_alloc_block(uint64_t size, uint32_t flags, const __Site *site)
{
    void *obj = rt_alloc_block_raw(size, flags);
    if (obj == NULL)
        return NULL;
    rt_trace_alloc((char *)__MM_HEADER(obj) - __MM_PREFIX, size, site);
    return obj;
}

__attribute__((noinline, cold, noreturn)) static void rt_panic_oom(const char *name, uint64_t size)
{
    char buf[256];
    int len = snprintf(buf,
                       sizeof(buf),
                       "cxy: out of memory allocating %s (%llu bytes)\n",
                       name ? name : "<object>",
                       (unsigned long long)size);
    if (len > 0) {
        size_t n = (size_t)len < sizeof(buf) ? (size_t)len : sizeof(buf) - 1;
        (void)write(2, buf, n);
    }
    __cxy_crash_notify_panic("out of memory", name, NULL, 0, 0, NULL);
    abort();
}

static inline void *rt_alloc_block_aligned_raw(uint64_t size, uint32_t align, uint32_t flags)
{
    if (align <= 16)
        return rt_alloc_block_raw(size, flags);
    size_t a = (size_t)align;
    if ((a & (a - 1)) != 0) {
        size_t p = 32;
        while (p < a && p < ((size_t)1 << 20))
            p <<= 1;
        a = p;
    }
    const size_t overhead = (size_t)__MM_PREFIX + sizeof(__ObjHeader);
    size_t rem = overhead % a;
    size_t frontPad = (rem == 0) ? a : (a - rem);
    if (frontPad < sizeof(void *))
        frontPad += a;
    if (size > (uint64_t)(SIZE_MAX - overhead - frontPad))
        return NULL;
    void *raw = NULL;
    if (posix_memalign(&raw, a, frontPad + overhead + (size_t)size) != 0 || raw == NULL)
        return NULL;
    char *base = (char *)raw + frontPad;
    ((void **)base)[-1] = raw;
    __ObjHeader *h = (__ObjHeader *)(base + __MM_PREFIX);
    __atomic_store_n(&h->weakFlags, __MM_CANARY | flags | __MM_WEAK_ONE, __ATOMIC_RELAXED);
    __atomic_store_n(&h->strong, 1, __ATOMIC_RELAXED);
    h->type = NULL;
    __atomic_fetch_add(&__cxy_mm_live_count, 1, __ATOMIC_RELAXED);
    return (char *)h + sizeof(__ObjHeader);
}

CXY_RT_EXPORT void *__mm_alloc(const __TypeInfo *type, const __Site *site)
{
    if (type == NULL)
        return NULL;
    void *obj = rt_alloc_block_aligned_raw(type->size, type->align, 0);
    if (__builtin_expect(obj == NULL, 0))
        rt_panic_oom(type->name, type->size);
    if (type->size > 0)
        memset(obj, 0, (size_t)type->size);
    __atomic_store_n(&__MM_HEADER(obj)->type, type, __ATOMIC_RELEASE);
    rt_trace_alloc((char *)__MM_HEADER(obj) - __MM_PREFIX, type->size, site);
    return obj;
}

CXY_RT_EXPORT sptr __mm_alloc_trace(const __TypeInfo *type, const __Site *site)
{
    sptr ptr = __mm_alloc(type, site);
    if (ptr == NULL)
        return NULL;
#if defined(ENABLE_MEMORY_TRACE)
    uint32_t tIdx = type->index;
    uint32_t sIdx = site ? site->index : 0xFFFFFFFFU;
    __cxy_mem_trace_count(tIdx, sIdx, type->size);
    __cxy_mem_trace_event(ptr, "alloc", __cxy_mem_header_refs(ptr),
                          site ? site->file : NULL,
                          site ? site->line : 0);
#else
    (void)site;
#endif
    return ptr;
}

CXY_RT_EXPORT void *__mm_retain(void *obj)
{
    if (obj == NULL)
        return NULL;
    __ObjHeader *h = __MM_HEADER(obj);
#ifndef NDEBUG
    uint32_t wf = __atomic_load_n(&h->weakFlags, __ATOMIC_RELAXED);
    if (CXY_UNLIKELY((wf & __MM_CANARY_MASK) != __MM_CANARY))
        __cxy_panic_mem(obj, __FILE__, __LINE__, "invalid pointer retain");
    if (CXY_UNLIKELY(wf & __MM_F_DYING))
        rt_mm_fault(h, __MM_FAULT_RETAIN_DYING);
#endif
    uint32_t old = __atomic_fetch_add(&h->strong, 1, __ATOMIC_RELAXED);
    if (CXY_UNLIKELY(old == 0))
        rt_mm_fault(h, __MM_FAULT_RETAIN_DYING);
    else if (CXY_UNLIKELY(old >= __MM_RC_LIMIT))
        rt_mm_fault(h, __MM_FAULT_OVERFLOW);
    return obj;
}

CXY_RT_EXPORT cxy_bool __mm_release(void *obj)
{
    if (obj == NULL)
        return cxy_false;
    __ObjHeader *h = __MM_HEADER(obj);
#ifndef NDEBUG
    uint32_t wf = __atomic_load_n(&h->weakFlags, __ATOMIC_RELAXED);
    if (CXY_UNLIKELY((wf & __MM_CANARY_MASK) != __MM_CANARY))
        __cxy_panic_mem(obj, __FILE__, __LINE__, "invalid smart pointer drop");
#endif
    uint32_t old = __atomic_fetch_sub(&h->strong, 1, __ATOMIC_RELEASE);
    if (CXY_LIKELY(old == 1)) {
        __atomic_thread_fence(__ATOMIC_ACQUIRE);
        rt_mm_destroy(h, obj);
        return cxy_true;
    }
    if (CXY_UNLIKELY(old == 0))
        rt_mm_fault(h, __MM_FAULT_UNDERFLOW);
    else if (CXY_UNLIKELY(old > __MM_RC_LIMIT))
        __atomic_store_n(&h->strong, __MM_RC_SATURATED, __ATOMIC_RELAXED);
    return cxy_false;
}

CXY_RT_EXPORT void *__mm_weak_retain(void *obj)
{
    if (obj == NULL)
        return NULL;
    __ObjHeader *h = __MM_HEADER(obj);
#ifndef NDEBUG
    uint32_t wf = __atomic_load_n(&h->weakFlags, __ATOMIC_RELAXED);
    if (CXY_UNLIKELY((wf & __MM_CANARY_MASK) != __MM_CANARY))
        __cxy_panic_mem(obj, __FILE__, __LINE__, "invalid pointer weak retain");
#endif
    uint32_t old = __atomic_fetch_add(&h->weakFlags, __MM_WEAK_ONE, __ATOMIC_RELAXED);
    if (CXY_UNLIKELY((old >> __MM_WEAK_SHIFT) >= __MM_WEAK_LIMIT))
        rt_mm_fault(h, __MM_FAULT_WEAK_OVERFLOW);
    return obj;
}

CXY_RT_EXPORT void __mm_weak_release(void *obj)
{
    if (obj == NULL)
        return;
    __ObjHeader *h = __MM_HEADER(obj);
    uint32_t cur = __atomic_load_n(&h->weakFlags, __ATOMIC_ACQUIRE);
#ifndef NDEBUG
    if (CXY_UNLIKELY((cur & __MM_CANARY_MASK) != __MM_CANARY))
        __cxy_panic_mem(obj, __FILE__, __LINE__, "invalid pointer weak release");
#endif
    for (;;) {
        uint32_t count = cur >> __MM_WEAK_SHIFT;
        if (CXY_UNLIKELY(count > __MM_WEAK_LIMIT)) {
            rt_saturate_weak(h);
            return;
        }
        if (CXY_UNLIKELY(count == 0)) {
            rt_mm_fault(h, __MM_FAULT_WEAK_UNDERFLOW);
            return;
        }
        if (count == 1) {
            if (CXY_UNLIKELY(__atomic_load_n(&h->strong, __ATOMIC_ACQUIRE) != 0 ||
                             !(cur & __MM_F_DYING))) {
                rt_mm_fault(h, __MM_FAULT_WEAK_UNDERFLOW);
                return;
            }
        }
        uint32_t next = cur - __MM_WEAK_ONE;
        if (__atomic_compare_exchange_n(
                &h->weakFlags, &cur, next, 1, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE)) {
            if (count == 1)
                rt_mm_free_block(h);
            return;
        }
    }
}

CXY_RT_EXPORT void *__mm_upgrade(void *obj)
{
    if (obj == NULL)
        return NULL;
    __ObjHeader *h = __MM_HEADER(obj);
#ifndef NDEBUG
    uint32_t wf = __atomic_load_n(&h->weakFlags, __ATOMIC_RELAXED);
    if (CXY_UNLIKELY((wf & __MM_CANARY_MASK) != __MM_CANARY))
        __cxy_panic_mem(obj, __FILE__, __LINE__, "invalid pointer upgrade");
#endif
    uint32_t strong = __atomic_load_n(&h->strong, __ATOMIC_RELAXED);
    while (strong != 0) {
        if (CXY_UNLIKELY(strong >= __MM_RC_LIMIT)) {
            __atomic_thread_fence(__ATOMIC_ACQUIRE);
            rt_mm_fault(h, __MM_FAULT_OVERFLOW);
            return obj;
        }
        if (__atomic_compare_exchange_n(
                &h->strong, &strong, strong + 1, 1, __ATOMIC_ACQUIRE, __ATOMIC_RELAXED))
            return obj;
    }
    return NULL;
}

CXY_RT_EXPORT void *__mm_check_live(void *obj, const char *file, uint64_t line)
{
    if (obj == NULL)
        return obj;
    __ObjHeader *h = __MM_HEADER(obj);
    uint32_t wf = __atomic_load_n(&h->weakFlags, __ATOMIC_RELAXED);
    if (CXY_UNLIKELY((wf & __MM_CANARY_MASK) != __MM_CANARY || (wf & __MM_F_DYING) != 0))
        __cxy_panic_mem(obj, file, line, "borrowed reference used after its owner was destroyed");
    return obj;
}

/* ----------------------------------------------------- container buffers */

#if defined(ENABLE_MEMORY_TRACE)
static void *rt_buffer_register(void *base, uint64_t bytes, const __Site *site)
{
    if (base == NULL)
        return NULL;
    __TraceHeader *th = (__TraceHeader *)base;
    memset(th, 0, sizeof(__TraceHeader));
    th->site = site;
    th->size = bytes;
    th->kind = __MM_KIND_BUFFER;
    __cxy_mem_trace_register(th);
    if (site != NULL && site->index != 0xFFFFFFFFU)
        __cxy_mem_trace_count(0xFFFFFFFFU, site->index, bytes);
    return (char *)base + sizeof(__TraceHeader);
}

CXY_RT_EXPORT void *__alloc_buffer_trace(uint64_t bytes, const __Site *site)
{
    if (bytes > (uint64_t)(SIZE_MAX - sizeof(__TraceHeader)))
        return NULL;
    return rt_buffer_register(malloc(sizeof(__TraceHeader) + (size_t)bytes), bytes, site);
}

CXY_RT_EXPORT void *__calloc_buffer_trace(uint64_t bytes, const __Site *site)
{
    if (bytes > (uint64_t)(SIZE_MAX - sizeof(__TraceHeader)))
        return NULL;
    return rt_buffer_register(calloc(1, sizeof(__TraceHeader) + (size_t)bytes), bytes, site);
}

CXY_RT_EXPORT void *__realloc_buffer_trace(void *old, uint64_t bytes, const __Site *site)
{
    if (old == NULL)
        return __alloc_buffer_trace(bytes, site);
    if (bytes > (uint64_t)(SIZE_MAX - sizeof(__TraceHeader)))
        return NULL;
    __TraceHeader *th = __MM_TRACE(old);
    uint64_t savedBirthTick = th->birthTick;
    __cxy_mem_trace_unregister(th);
    void *grown = realloc(th, sizeof(__TraceHeader) + (size_t)bytes);
    if (grown == NULL) {
        __cxy_mem_trace_register(th);
        __atomic_store_n(&th->birthTick, savedBirthTick, __ATOMIC_RELEASE);
        return NULL;
    }
    return rt_buffer_register(grown, bytes, site);
}

CXY_RT_EXPORT void *__alloc_buffer(uint64_t bytes)
{
    return __alloc_buffer_trace(bytes, NULL);
}

CXY_RT_EXPORT void *__calloc_buffer(uint64_t bytes)
{
    return __calloc_buffer_trace(bytes, NULL);
}

CXY_RT_EXPORT void *__realloc_buffer(void *old, uint64_t bytes)
{
    return __realloc_buffer_trace(old, bytes, NULL);
}

CXY_RT_EXPORT void __free_buffer(void *ptr)
{
    if (ptr == NULL)
        return;
    __TraceHeader *th = __MM_TRACE(ptr);
    __cxy_mem_trace_unregister(th);
    free(th);
}
#else /* !ENABLE_MEMORY_TRACE */
CXY_RT_EXPORT void *__alloc_buffer(uint64_t bytes)
{
    return malloc(bytes);
}

CXY_RT_EXPORT void *__calloc_buffer(uint64_t bytes)
{
    return calloc(1, bytes);
}

CXY_RT_EXPORT void *__realloc_buffer(void *old, uint64_t bytes)
{
    return realloc(old, bytes);
}

CXY_RT_EXPORT void *__alloc_buffer_trace(uint64_t bytes, const __Site *site)
{
    (void)site;
    return malloc(bytes);
}

CXY_RT_EXPORT void *__calloc_buffer_trace(uint64_t bytes, const __Site *site)
{
    (void)site;
    return calloc(1, bytes);
}

CXY_RT_EXPORT void *__realloc_buffer_trace(void *old, uint64_t bytes, const __Site *site)
{
    (void)site;
    return realloc(old, bytes);
}

CXY_RT_EXPORT void __free_buffer(void *ptr)
{
    free(ptr);
}
#endif

/* ----------------------------------------------------- smart_ptr shims */

CXY_RT_EXPORT sptr __smart_ptr_alloc(uint64_t size, sptr_dctor dctor)
{
    void *obj = rt_alloc_block_raw(size, __MM_F_LEGACY);
    if (CXY_UNLIKELY(obj == NULL))
        rt_panic_oom("<object>", size);
    __MM_HEADER(obj)->legacyDtor = dctor;
    rt_trace_alloc((char *)__MM_HEADER(obj) - __MM_PREFIX, size, NULL);
    return obj;
}

CXY_RT_EXPORT sptr __smart_ptr_get(sptr ptr)
{
    return __mm_retain(ptr);
}

CXY_RT_EXPORT cxy_bool __smart_ptr_drop(sptr ptr)
{
    return __mm_release(ptr);
}

CXY_RT_EXPORT sptr __smart_ptr_alloc_trace(uint64_t size, sptr_dctor dctor, const char *path, uint64_t line)
{
    sptr ptr = __smart_ptr_alloc(size, dctor);
    if (ptr == NULL)
        return NULL;
#if defined(ENABLE_MEMORY_TRACE)
    __cxy_mem_trace_event(ptr, "alloc", __cxy_mem_header_refs(ptr), path, line);
#else
    (void)path;
    (void)line;
#endif
    return ptr;
}

CXY_RT_EXPORT sptr __smart_ptr_get_trace(sptr ptr, const char *path, uint64_t line)
{
    if (ptr == NULL)
        return NULL;
#ifndef NDEBUG
    uint32_t wf = __atomic_load_n(&__MM_HEADER(ptr)->weakFlags, __ATOMIC_RELAXED);
    if (CXY_UNLIKELY((wf & __MM_CANARY_MASK) != __MM_CANARY))
        __cxy_panic_mem(ptr, path, line, "invalid pointer retain");
#endif
    sptr res = __smart_ptr_get(ptr);
#if defined(ENABLE_MEMORY_TRACE)
    __cxy_mem_trace_event(res, "get", __cxy_mem_header_refs(res), path, line);
#else
    (void)path;
    (void)line;
#endif
    return res;
}

CXY_RT_EXPORT cxy_bool __smart_ptr_drop_trace(sptr ptr, const char *path, uint64_t line)
{
    if (ptr == NULL)
        return cxy_false;
#ifndef NDEBUG
    uint32_t wf = __atomic_load_n(&__MM_HEADER(ptr)->weakFlags, __ATOMIC_RELAXED);
    if (CXY_UNLIKELY((wf & __MM_CANARY_MASK) != __MM_CANARY))
        __cxy_panic_mem(ptr, path, line, "invalid smart pointer drop");
#endif
#if defined(ENABLE_MEMORY_TRACE)
    __cxy_mem_trace_event(ptr, "drop", __cxy_mem_header_refs(ptr), path, line);
#else
    (void)path;
    (void)line;
#endif
    return __smart_ptr_drop(ptr);
}
