// Memory manager core: object header, reference counts, allocation, release.
// Pasted after prologue.h. Design: docs/stage/memory-manager.md

typedef struct __TypeInfo __TypeInfo;
typedef struct __Site __Site;

// One record per class, emitted by the compiler (phase 1b). Unused until then.
struct __TypeInfo {
    const char *name;
    uint64_t size;
    uint32_t align, kind;
    void (*deinit)(void *obj);
    void (*dropFields)(void *obj);
    void (*visit)(void *obj, void *visitor);
    uint32_t index;
};

// An allocation point, emitted as a constant in trace builds (phase 1c)
struct __Site {
    const char *file;
    uint32_t line, column;
    const char *function;
    uint32_t index;
};

// weakFlags: bits 0-3 flags, bits 4-7 live canary (debug checks), bits 8-31 weak
// count (phase 8). Trace data never lives in this header (it sits before it).
typedef struct __attribute__((aligned(16))) __ObjHeader {
    uint32_t strong;
    uint32_t weakFlags;
    union {
        const __TypeInfo *type;
        sptr_dctor legacyDtor; // objects from __smart_ptr_alloc, until phase 1b
    };
} __ObjHeader;

#define __MM_F_DYING 0x01U
#define __MM_F_CONSTRUCTED 0x02U
#define __MM_F_SHARED 0x04U
#define __MM_F_LEGACY 0x08U
#define __MM_CANARY 0x60U
#define __MM_CANARY_MASK 0xF0U
#define __MM_DEAD 0xDEADDEADU

// Counts saturate instead of wrapping: above the limit an object is never freed
#define __MM_RC_LIMIT 0x40000000U
#define __MM_RC_SATURATED 0xC0000000U

#define __MM_FAULT_OVERFLOW 1
#define __MM_FAULT_UNDERFLOW 2
#define __MM_FAULT_RETAIN_DYING 3
#define __MM_FAULT_DANGLING_REF 4
#define __MM_FAULT_WEAK_OVERFLOW 5
#define __MM_FAULT_WEAK_UNDERFLOW 6

// The weak count lives in the top 24 bits of weakFlags. Every live object holds one
// of it on behalf of all its owners together: it is released when the last owner
// goes, and the block is freed when the count reaches zero.
#define __MM_WEAK_SHIFT 8
#define __MM_WEAK_ONE (1U << __MM_WEAK_SHIFT)
#define __MM_WEAK_MAX 0xFFFFFFU
#define __MM_WEAK_LIMIT 0x400000U
#define __MM_WEAK_SATURATED 0xC00000U
#define __MM_FLAG_MASK 0xFFU

// Layout checks: the trace library and generated code assume these offsets
_Static_assert(sizeof(__ObjHeader) == 16, "object header must stay 16 bytes");
_Static_assert(__builtin_offsetof(__ObjHeader, strong) == 0, "strong offset");
_Static_assert(__builtin_offsetof(__ObjHeader, weakFlags) == 4, "weakFlags offset");
_Static_assert(__builtin_offsetof(__ObjHeader, type) == 8, "type offset");
_Static_assert(_Alignof(__ObjHeader) == 16, "object header must be 16-byte aligned");

#define __MM_HEADER(obj) ((__ObjHeader *)((char *)(obj) - sizeof(__ObjHeader)))

// Memory trace hooks. Builds with memory trace add mm_trace.h after this file: it
// defines the hooks and puts a registry entry of __MM_PREFIX bytes in front of every
// block. Without it the hooks compile to nothing.
#if defined(ENABLE_MEMORY_TRACE)
#define __MM_PREFIX 64
static inline void __mm_trace_alloc(void *base, uint64_t size, const __Site *site);
static inline void __mm_trace_destroy(__ObjHeader *h);
static inline void __mm_trace_zombie(__ObjHeader *h);
static inline void __mm_trace_free(__ObjHeader *h);
static inline void __mm_trace_dump(void *ptr);
static inline void __mm_trace_report(void);
#else
#define __MM_PREFIX 0
#define __cxy_start_runtime()
static inline void __mm_trace_alloc(void *base, uint64_t size, const __Site *site)
{
    (void)base;
    (void)size;
    (void)site;
}
static inline void __mm_trace_destroy(__ObjHeader *h)
{
    (void)h;
}
static inline void __mm_trace_zombie(__ObjHeader *h)
{
    (void)h;
}
static inline void __mm_trace_free(__ObjHeader *h)
{
    (void)h;
}
static inline void __mm_trace_dump(void *ptr)
{
    (void)ptr;
}
static inline void __mm_trace_report(void) {}
#endif

// Single exit sequence (destructor priorities are not portable to Mach-O):
// thread finalizers, module finalizers, then the leak report.
__attribute__((destructor)) static void __cxy_shutdown(void)
{
    __cxy_run_thread_finis();
    unsigned count = __atomic_load_n(&__cxy_process_fini_count, __ATOMIC_ACQUIRE);
    for (unsigned i = count; i > 0; i--)
        __cxy_process_finis[i - 1]();
    __mm_trace_report();
}

static inline void __cxy_panic_mem(sptr ptr, const char *file, uint64_t line, const char *msg)
{
    __ObjHeader *mem = ptr ? __MM_HEADER(ptr) : nullptr;
    const char *reason = "Wild Pointer / Corrupted Header";
    if (ptr == nullptr) {
        reason = "Null Pointer Dereference";
    }
    else if (((unsigned long)ptr & 0x0F) != 0) {
        reason = "Misaligned / Interior Pointer (Offset into object)";
    }
    else if (mem != nullptr && __atomic_load_n(&mem->weakFlags, __ATOMIC_RELAXED) == __MM_DEAD) {
        reason = "USE-AFTER-FREE / DOUBLE-DROP (Object already destroyed and freed)";
    }
    else if (mem != nullptr &&
             (__atomic_load_n(&mem->weakFlags, __ATOMIC_RELAXED) & (__MM_CANARY_MASK | __MM_F_DYING)) ==
                 (__MM_CANARY | __MM_F_DYING)) {
        reason = "ZOMBIE OBJECT (Destroyed, held alive by weak reference)";
    }

    const char *safeMsg = msg ? msg : "<null>";
    char buf[256];
    write(2, "panic: ", 7);
    write(2, safeMsg, strlen(safeMsg));
    int len = snprintf(buf, sizeof(buf), " [%s] ptr=%p\n  @ %s:%llu:0\n",
                       reason,
                       ptr,
                       file ? file : "<unknown>",
                       (unsigned long long)line);
    if (len > 0) {
        uint64_t n = (uint64_t)len < sizeof(buf) ? (uint64_t)len : (uint64_t)(sizeof(buf) - 1);
        write(2, buf, n);
    }
    __mm_trace_dump(ptr);
    __cxy_crash_notify_panic("memory fault", msg, file, line, 0, ptr);
    abort();
}

// Runtime unit tests observe faults instead of aborting
#if defined(CXY_RUNTIME_TEST)
#if defined(CXY_SHARDED) && !defined(CXY_SHARD_RT)
extern void (*__mm_fault_hook)(int kind, void *obj);
#elif defined(CXY_SHARD_RT)
void (*__mm_fault_hook)(int kind, void *obj);
#else
static void (*__mm_fault_hook)(int kind, void *obj);
#endif
#endif

// Clamps the 24-bit weak count to __MM_WEAK_SATURATED while preserving flags
static inline void __mm_saturate_weak(__ObjHeader *h)
{
    uint32_t cur = __atomic_load_n(&h->weakFlags, __ATOMIC_RELAXED);
    for (;;) {
        uint32_t next = (cur & __MM_FLAG_MASK) | (__MM_WEAK_SATURATED << __MM_WEAK_SHIFT);
        if (cur == next)
            return;
        if (__atomic_compare_exchange_n(
                &h->weakFlags, &cur, next, true, __ATOMIC_RELAXED, __ATOMIC_RELAXED))
            return;
    }
}

// Slow path of a count fault. The count is saturated first so that nothing can
// free the object afterwards. Overflow aborts only in strict mode, underflow and
// retaining a dying object abort in debug builds.
__attribute__((noinline, cold)) static void __mm_fault(__ObjHeader *h, int kind)
{
    if (kind == __MM_FAULT_WEAK_OVERFLOW || kind == __MM_FAULT_WEAK_UNDERFLOW)
        __mm_saturate_weak(h);
    else if (kind != __MM_FAULT_RETAIN_DYING)
        __atomic_store_n(&h->strong, __MM_RC_SATURATED, __ATOMIC_RELAXED);
#if defined(CXY_RUNTIME_TEST)
    if (__mm_fault_hook != nullptr) {
        __mm_fault_hook(kind, (char *)h + sizeof(__ObjHeader));
        return;
    }
#endif
    const char *msg = nullptr;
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
    if (msg != nullptr)
        __cxy_panic_mem((char *)h + sizeof(__ObjHeader), nullptr, 0, msg);
}

/* --------------------------------------------------------------- freeing */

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
// Freed blocks wait here (oldest freed first) so a late use still sees poison
#define __MM_QUARANTINE_SLOTS 128
#if defined(CXY_SHARDED) && !defined(CXY_SHARD_RT)
extern void *__mm_quarantine[__MM_QUARANTINE_SLOTS];
extern unsigned __mm_quarantine_pos;
#elif defined(CXY_SHARD_RT)
void *__mm_quarantine[__MM_QUARANTINE_SLOTS];
unsigned __mm_quarantine_pos;
#else
static void *__mm_quarantine[__MM_QUARANTINE_SLOTS];
static unsigned __mm_quarantine_pos;
#endif
#endif
#endif

#if !defined(CXY_SHARDED) || defined(CXY_SHARD_RT)
__attribute__((constructor)) static void __cxy_mm_crash_register(void)
{
#if !defined(NDEBUG) && !defined(__MM_ASAN)
    __cxy_crash_register_mm(__mm_quarantine, __MM_QUARANTINE_SLOTS, __MM_PREFIX, nullptr);
#else
    __cxy_crash_register_mm(nullptr, 0, __MM_PREFIX, nullptr);
#endif
}
#endif

static inline void *__mm_block_raw_ptr(__ObjHeader *h, uint32_t wf)
{
    void *base = (char *)h - __MM_PREFIX;
    if (!(wf & __MM_F_LEGACY) && h->type != nullptr && h->type->align > 16)
        return ((void **)base)[-1];
    return base;
}

#if !defined(NDEBUG)
// What is left of a destroyed object must not be read: a zombie block waits for its
// weak references, a freed one for the quarantine
static inline void __mm_poison_payload(__ObjHeader *h)
{
    uint32_t wf = __atomic_load_n(&h->weakFlags, __ATOMIC_RELAXED);
    void *raw = __mm_block_raw_ptr(h, wf);
    unsigned long total = __MM_BLOCK_SIZE(raw);
    unsigned long used = (unsigned long)((char *)h + sizeof(__ObjHeader) - (char *)raw);
    if (total > used)
        memset((char *)raw + used, 0xDD, total - used);
}
#endif

// Frees an object block. Debug builds poison it and delay the real free.
static inline void __mm_free_block(__ObjHeader *h)
{
    __mm_trace_free(h);
    uint32_t wf = __atomic_load_n(&h->weakFlags, __ATOMIC_RELAXED);
    void *base = (char *)h - __MM_PREFIX;
    void *raw = __mm_block_raw_ptr(h, wf);
#if !defined(NDEBUG)
    __mm_poison_payload(h);
    __atomic_store_n(&h->weakFlags, __MM_DEAD, __ATOMIC_RELAXED);
#if !defined(__MM_ASAN)
    if (raw == base) {
        unsigned slot = __atomic_fetch_add(&__mm_quarantine_pos, 1, __ATOMIC_RELAXED) %
                        __MM_QUARANTINE_SLOTS;
        raw = __atomic_exchange_n(&__mm_quarantine[slot], base, __ATOMIC_ACQ_REL);
        if (raw == nullptr)
            return;
    }
#endif
#endif
    free(raw);
}

// Live RC object counter for per-test leak detection (`cxy test --check-leaks`)
#if defined(CXY_SHARDED) && !defined(CXY_SHARD_RT)
extern int64_t __cxy_mm_live_count;
#elif defined(CXY_SHARD_RT)
int64_t __cxy_mm_live_count = 0;
#else
static int64_t __cxy_mm_live_count = 0;
#endif

static inline uint64_t __cxy_mm_live_objects(void)
{
    int64_t v = __atomic_load_n(&__cxy_mm_live_count, __ATOMIC_ACQUIRE);
    return v > 0 ? (uint64_t)v : 0ULL;
}

static inline void __mm_destroy(__ObjHeader *h, void *obj)
{
    __atomic_fetch_sub(&__cxy_mm_live_count, 1, __ATOMIC_RELEASE);
    uint32_t wf = __atomic_fetch_or(&h->weakFlags, __MM_F_DYING, __ATOMIC_RELEASE);
    if (wf & __MM_F_LEGACY) {
        if (h->legacyDtor != nullptr)
            h->legacyDtor(obj);
    }
    else if (h->type != nullptr) {
        if (h->type->deinit != nullptr)
            h->type->deinit(obj);
        if (h->type->dropFields != nullptr)
            h->type->dropFields(obj);
    }
    __mm_trace_destroy(h);
#ifndef NDEBUG
    __mm_poison_payload(h);
#endif
    // The owners are gone: give up their weak count. The block is freed now unless a
    // weak reference is still around, the last one to go frees it. With one around
    // the entry in the registry becomes a zombie first: after the release below the
    // block may already be gone. With none, none can appear (no owner is left to
    // make one), so the count read here cannot grow.
    if ((__atomic_load_n(&h->weakFlags, __ATOMIC_RELAXED) >> __MM_WEAK_SHIFT) > 1)
        __mm_trace_zombie(h);
    uint32_t old = __atomic_fetch_sub(&h->weakFlags, __MM_WEAK_ONE, __ATOMIC_ACQ_REL);
    uint32_t oldCount = old >> __MM_WEAK_SHIFT;
    if (oldCount == 1)
        __mm_free_block(h);
    else if (unlikely(oldCount > __MM_WEAK_LIMIT))
        __mm_saturate_weak(h);
}

/* ------------------------------------------------------------- allocation */

static inline void *__mm_alloc_block_raw(uint64_t size, uint32_t flags)
{
    const uint64_t overhead = (uint64_t)__MM_PREFIX + (uint64_t)sizeof(__ObjHeader);
    if (size > (uint64_t)(~(unsigned long)0) - overhead)
        return nullptr;
    char *base = (char *)malloc((unsigned long)(overhead + size));
    if (base == nullptr)
        return nullptr;
    __ObjHeader *h = (__ObjHeader *)(base + __MM_PREFIX);
    __atomic_store_n(&h->weakFlags, __MM_CANARY | flags | __MM_WEAK_ONE, __ATOMIC_RELAXED);
    __atomic_store_n(&h->strong, 1, __ATOMIC_RELAXED);
    h->type = nullptr;
    __atomic_fetch_add(&__cxy_mm_live_count, 1, __ATOMIC_RELAXED);
    return (char *)h + sizeof(__ObjHeader);
}

// Block with a live header, strong = 1. The payload is not initialized. Trace
// builds register it, `site` may be null.
static inline void *__mm_alloc_block(uint64_t size, uint32_t flags, const __Site *site)
{
    void *obj = __mm_alloc_block_raw(size, flags);
    if (obj == nullptr)
        return nullptr;
    __mm_trace_alloc((char *)__MM_HEADER(obj) - __MM_PREFIX, size, site);
    return obj;
}

#if defined(CXY_SHARDED) && !defined(CXY_SHARD_RT)
__attribute__((noreturn)) extern void __cxy_panic_oom(const char *name, uint64_t size);
#else
#if defined(CXY_SHARD_RT)
__attribute__((noinline, cold, noreturn)) void __cxy_panic_oom(const char *name, uint64_t size)
#else
__attribute__((noinline, cold, noreturn)) static void __cxy_panic_oom(const char *name, uint64_t size)
#endif
{
    char buf[256];
    int len = snprintf(buf,
                       sizeof(buf),
                       "cxy: out of memory allocating %s (%llu bytes)\n",
                       name ? name : "<object>",
                       (unsigned long long)size);
    if (len > 0) {
        uint64_t n = (uint64_t)len < sizeof(buf) ? (uint64_t)len : (uint64_t)(sizeof(buf) - 1);
        write(2, buf, n);
    }
    __cxy_crash_notify_panic("out of memory", name, nullptr, 0, 0, nullptr);
    abort();
}
#endif

static inline void *__mm_alloc_block_aligned_raw(uint64_t size, uint32_t align, uint32_t flags)
{
    if (align <= 16)
        return __mm_alloc_block_raw(size, flags);
    uint64_t a = (uint64_t)align;
    if ((a & (a - 1)) != 0) {
        uint64_t p = 32;
        while (p < a && p < (1ULL << 20))
            p <<= 1;
        a = p;
    }
    const uint64_t overhead = (uint64_t)__MM_PREFIX + (uint64_t)sizeof(__ObjHeader);
    uint64_t rem = overhead % a;
    uint64_t frontPad = (rem == 0) ? a : (a - rem);
    if (frontPad < sizeof(void *))
        frontPad += a;
    if (size > (uint64_t)(~(unsigned long)0) - overhead - frontPad)
        return nullptr;
    void *raw = nullptr;
    if (posix_memalign(&raw, (unsigned long)a, (unsigned long)(frontPad + overhead + size)) != 0 || raw == nullptr)
        return nullptr;
    char *base = (char *)raw + frontPad;
    ((void **)base)[-1] = raw;
    __ObjHeader *h = (__ObjHeader *)(base + __MM_PREFIX);
    __atomic_store_n(&h->weakFlags, __MM_CANARY | flags | __MM_WEAK_ONE, __ATOMIC_RELAXED);
    __atomic_store_n(&h->strong, 1, __ATOMIC_RELAXED);
    h->type = nullptr;
    __atomic_fetch_add(&__cxy_mm_live_count, 1, __ATOMIC_RELAXED);
    return (char *)h + sizeof(__ObjHeader);
}

// Typed allocation: strong = 1, payload zeroed. `site` is used by trace builds.
static inline void *__mm_alloc(const __TypeInfo *type, const __Site *site)
{
    if (type == nullptr)
        return nullptr;
    void *obj = __mm_alloc_block_aligned_raw(type->size, type->align, 0);
    if (unlikely(obj == nullptr))
        __cxy_panic_oom(type->name, type->size);
    if (type->size > 0)
        memset(obj, 0, (unsigned long)type->size);
    __atomic_store_n(&__MM_HEADER(obj)->type, type, __ATOMIC_RELEASE);
    __mm_trace_alloc((char *)__MM_HEADER(obj) - __MM_PREFIX, type->size, site);
    return obj;
}

static inline void *__mm_retain(void *obj)
{
    if (obj == nullptr)
        return nullptr;
    __ObjHeader *h = __MM_HEADER(obj);
#ifndef NDEBUG
    uint32_t wf = __atomic_load_n(&h->weakFlags, __ATOMIC_RELAXED);
    if (unlikely((wf & __MM_CANARY_MASK) != __MM_CANARY)) {
        __cxy_panic_mem(obj, __FILE__, __LINE__, "invalid pointer retain");
    }
    if (unlikely(wf & __MM_F_DYING))
        __mm_fault(h, __MM_FAULT_RETAIN_DYING);
#endif
    uint32_t old = __atomic_fetch_add(&h->strong, 1, __ATOMIC_RELAXED);
    if (unlikely(old == 0))
        __mm_fault(h, __MM_FAULT_RETAIN_DYING);
    else if (unlikely(old >= __MM_RC_LIMIT))
        __mm_fault(h, __MM_FAULT_OVERFLOW);
    return obj;
}

// Returns true when this release destroyed the object
static inline bool __mm_release(void *obj)
{
    if (obj == nullptr)
        return false;
    __ObjHeader *h = __MM_HEADER(obj);
#ifndef NDEBUG
    uint32_t wf = __atomic_load_n(&h->weakFlags, __ATOMIC_RELAXED);
    if (unlikely((wf & __MM_CANARY_MASK) != __MM_CANARY)) {
        __cxy_panic_mem(obj, __FILE__, __LINE__, "invalid smart pointer drop");
    }
#endif
    uint32_t old = __atomic_fetch_sub(&h->strong, 1, __ATOMIC_RELEASE);
    if (likely(old == 1)) {
        __atomic_thread_fence(__ATOMIC_ACQUIRE);
        __mm_destroy(h, obj);
        return true;
    }
    if (unlikely(old == 0))
        __mm_fault(h, __MM_FAULT_UNDERFLOW);
    else if (unlikely(old > __MM_RC_LIMIT))
        __atomic_store_n(&h->strong, __MM_RC_SATURATED, __ATOMIC_RELAXED);
    return false;
}

/* ------------------------------------------------------ weak references */

// A weak reference keeps the block, not the object. It is made from a live owner.
static inline void *__mm_weak_retain(void *obj)
{
    if (obj == nullptr)
        return nullptr;
    __ObjHeader *h = __MM_HEADER(obj);
#ifndef NDEBUG
    uint32_t wf = __atomic_load_n(&h->weakFlags, __ATOMIC_RELAXED);
    if (unlikely((wf & __MM_CANARY_MASK) != __MM_CANARY))
        __cxy_panic_mem(obj, __FILE__, __LINE__, "invalid pointer weak retain");
#endif
    uint32_t old = __atomic_fetch_add(&h->weakFlags, __MM_WEAK_ONE, __ATOMIC_RELAXED);
    if (unlikely((old >> __MM_WEAK_SHIFT) >= __MM_WEAK_LIMIT))
        __mm_fault(h, __MM_FAULT_WEAK_OVERFLOW);
    return obj;
}

static inline void __mm_weak_release(void *obj)
{
    if (obj == nullptr)
        return;
    __ObjHeader *h = __MM_HEADER(obj);
    uint32_t cur = __atomic_load_n(&h->weakFlags, __ATOMIC_ACQUIRE);
#ifndef NDEBUG
    if (unlikely((cur & __MM_CANARY_MASK) != __MM_CANARY))
        __cxy_panic_mem(obj, __FILE__, __LINE__, "invalid pointer weak release");
#endif
    for (;;) {
        uint32_t count = cur >> __MM_WEAK_SHIFT;
        if (unlikely(count > __MM_WEAK_LIMIT)) {
            __mm_saturate_weak(h);
            return;
        }
        if (unlikely(count == 0)) {
            __mm_fault(h, __MM_FAULT_WEAK_UNDERFLOW);
            return;
        }
        // the count never gets below the one the owners hold, a release past it is a bug
        if (count == 1) {
            if (unlikely(__atomic_load_n(&h->strong, __ATOMIC_ACQUIRE) != 0 ||
                         !(cur & __MM_F_DYING))) {
                __mm_fault(h, __MM_FAULT_WEAK_UNDERFLOW);
                return;
            }
        }
        uint32_t next = cur - __MM_WEAK_ONE;
        if (__atomic_compare_exchange_n(
                &h->weakFlags, &cur, next, true, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE)) {
            if (count == 1)
                __mm_free_block(h);
            return;
        }
    }
}

// A new owner if the object is still alive, null otherwise. The count only goes up
// from a non-zero value, so an object that is being destroyed cannot come back.
static inline void *__mm_upgrade(void *obj)
{
    if (obj == nullptr)
        return nullptr;
    __ObjHeader *h = __MM_HEADER(obj);
#ifndef NDEBUG
    uint32_t wf = __atomic_load_n(&h->weakFlags, __ATOMIC_RELAXED);
    if (unlikely((wf & __MM_CANARY_MASK) != __MM_CANARY))
        __cxy_panic_mem(obj, __FILE__, __LINE__, "invalid pointer upgrade");
#endif
    uint32_t strong = __atomic_load_n(&h->strong, __ATOMIC_RELAXED);
    while (strong != 0) {
        if (unlikely(strong >= __MM_RC_LIMIT)) {
            __atomic_thread_fence(__ATOMIC_ACQUIRE);
            __mm_fault(h, __MM_FAULT_OVERFLOW);
            return obj;
        }
        if (__atomic_compare_exchange_n(
                &h->strong, &strong, strong + 1, true, __ATOMIC_ACQUIRE, __ATOMIC_RELAXED))
            return obj;
    }
    return nullptr;
}

/* ------------------------------------------------- borrowed references */

// A `&T` read from a field or returned by a call carries no count. Debug builds
// check the header before the borrow is used, release builds read it as is.
#ifndef NDEBUG
__attribute__((noinline, cold)) static void __mm_dangling(void *obj, const char *file, uint64_t line)
{
#if defined(CXY_RUNTIME_TEST)
    if (__mm_fault_hook != nullptr) {
        __mm_fault_hook(__MM_FAULT_DANGLING_REF, obj);
        return;
    }
#endif
    __cxy_panic_mem(obj, file, line, "borrowed reference used after its owner was destroyed");
}

static inline void *__mm_check_live(void *obj, const char *file, uint64_t line)
{
    if (obj == nullptr)
        return obj;
    __ObjHeader *h = __MM_HEADER(obj);
    uint32_t wf = __atomic_load_n(&h->weakFlags, __ATOMIC_RELAXED);
    if (unlikely((wf & __MM_CANARY_MASK) != __MM_CANARY || (wf & __MM_F_DYING) != 0))
        __mm_dangling(obj, file, line);
    return obj;
}
#define __mm_ref(p, file, line) ((__typeof__(p))__mm_check_live((p), (file), (line)))
#else
#define __mm_ref(p, file, line) (p)
#endif

/* ------------------------------------------------- container storage */

// Storage owned by exactly one container. Release builds call libc directly: no
// header, no bookkeeping. Builds with memory trace use the forms in mm_trace.h,
// which register the block with its allocation point.
#if !defined(ENABLE_MEMORY_TRACE)
static inline void *__alloc_buffer(uint64_t bytes)
{
    return malloc(bytes);
}

static inline void *__calloc_buffer(uint64_t bytes)
{
    return calloc(1, bytes);
}

static inline void *__realloc_buffer(void *old, uint64_t bytes)
{
    return realloc(old, bytes);
}

static inline void __free_buffer(void *ptr)
{
    free(ptr);
}
#endif

/* ------------------------------------------------- shims for generated code */

static inline sptr __smart_ptr_alloc(uint64_t size, sptr_dctor dctor)
{
    void *obj = __mm_alloc_block_raw(size, __MM_F_LEGACY);
    if (unlikely(obj == nullptr))
        __cxy_panic_oom("<object>", size);
    __MM_HEADER(obj)->legacyDtor = dctor;
    __mm_trace_alloc((char *)__MM_HEADER(obj) - __MM_PREFIX, size, nullptr);
    return obj;
}

static inline sptr __smart_ptr_get(sptr ptr)
{
    return __mm_retain(ptr);
}

static inline bool __smart_ptr_drop(sptr ptr)
{
    return __mm_release(ptr);
}

// Builds with memory trace define the real `_trace` forms in mm_trace.h. Without
// it, path and line are always literals from codegen, so dropping them is safe
#if !defined(ENABLE_MEMORY_TRACE)
#define __mm_alloc_trace(type, site) __mm_alloc(type, nullptr)
#define __smart_ptr_alloc_trace(size, dctor, path, line) __smart_ptr_alloc(size, dctor)
#define __smart_ptr_get_trace(ptr, path, line) __smart_ptr_get(ptr)
#define __smart_ptr_drop_trace(ptr, path, line) __smart_ptr_drop(ptr)
#endif
