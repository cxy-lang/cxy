/* Shared Cxy runtime declarations (`libcxy-rt` / `libcxy-rt-trace`).
 * Emitted in place of inline `mm.h`, `mm_trace.h`, and per-TU fini tables
 * when compiling with `--shared-rt` or `--plugin`, so host and plugins share
 * one RC memory manager, one fini registry, and one memory-trace registry.
 */

#ifndef CXY_SHARED_RT_H
#define CXY_SHARED_RT_H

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
#define __MM_HEADER(obj) ((__ObjHeader *)((char *)(obj) - sizeof(__ObjHeader)))

typedef struct __Visitor {
    void (*edge)(struct __Visitor *v, const void *from, const void *to);
    uint64_t (*bufferBytes)(struct __Visitor *v, const void *ptr);
    void (*borrow)(struct __Visitor *v, const void *from, const void *to);
    void *ctx;
} __Visitor;

typedef struct __RootInfo {
    const char *name;
    void *addr;
    uint64_t size;
    void (*visit)(void *visitor, void *root);
} __RootInfo;

static inline void __visit_edge(void *visitor, void *from, void *to)
{
    if (to != nullptr)
        ((__Visitor *)visitor)->edge((__Visitor *)visitor, from, to);
}

static inline void __visit_borrow(void *visitor, void *from, void *to)
{
    __Visitor *v = (__Visitor *)visitor;
    if (to != nullptr && v->borrow != nullptr)
        v->borrow(v, from, to);
}

static inline void __visit_buffer(void *visitor,
                                  void *owner,
                                  void *buf,
                                  uint64_t elemSize,
                                  void (*elem)(void *visitor, void *buf, void *slot))
{
    if (buf == nullptr)
        return;
    __Visitor *v = (__Visitor *)visitor;
    uint64_t bytes = v->bufferBytes(v, buf);
    if (bytes == 0)
        return;
    v->edge(v, owner, buf);
    if (elem == nullptr || elemSize == 0)
        return;
    for (uint64_t off = 0; off + elemSize <= bytes; off += elemSize)
        elem(visitor, buf, (char *)buf + off);
}

/* Runtime version / capabilities */
extern uint32_t __cxy_rt_version(void);
extern bool __cxy_rt_is_traced(void);
extern void __cxy_start_runtime(void);

/* Shared thread & process finalizer registry */
extern void __cxy_register_thread_fini(void (*fn)(void));
extern void __cxy_run_thread_finis(void);
extern void __cxy_register_process_fini(void (*fn)(void));

/* Shared RC memory manager & buffer allocator */
extern void __cxy_panic_mem(sptr ptr, const char *file, uint64_t line, const char *msg);
extern void __cxy_crash_register_mm(void *const *quarantine, uint32_t quarantineSlots, uint32_t tracePrefix, void (*traceDump)(void *ptr));
extern void __cxy_crash_register_symtab(const void *syms, uint32_t symCount, const void *types, uint32_t typeCount);
extern void __cxy_crash_notify_panic(const char *kind, const char *msg, const char *file, uint64_t line, uint64_t col, const void *ptr);
extern void __cxy_crash_print_backtrace(int skip);
extern void *__mm_alloc_block(uint64_t size, uint32_t flags, const __Site *site);
extern void *__mm_alloc(const __TypeInfo *type, const __Site *site);
extern sptr __mm_alloc_trace(const __TypeInfo *type, const __Site *site);
extern void *__mm_retain(void *obj);
extern bool __mm_release(void *obj);
extern void *__mm_weak_retain(void *obj);
extern void __mm_weak_release(void *obj);
extern void *__mm_upgrade(void *obj);
extern void *__mm_check_live(void *obj, const char *file, uint64_t line);
extern uint64_t __cxy_mm_live_objects(void);

#ifndef NDEBUG
#define __mm_ref(p, file, line) ((__typeof__(p))__mm_check_live((p), (file), (line)))
#else
#define __mm_ref(p, file, line) (p)
#endif

extern void *__alloc_buffer(uint64_t bytes);
extern void *__calloc_buffer(uint64_t bytes);
extern void *__realloc_buffer(void *old, uint64_t bytes);
extern void *__alloc_buffer_trace(uint64_t bytes, const __Site *site);
extern void *__calloc_buffer_trace(uint64_t bytes, const __Site *site);
extern void *__realloc_buffer_trace(void *old, uint64_t bytes, const __Site *site);
extern void __free_buffer(void *ptr);

extern sptr __smart_ptr_alloc(uint64_t size, sptr_dctor dctor);
extern sptr __smart_ptr_get(sptr ptr);
extern bool __smart_ptr_drop(sptr ptr);
extern sptr __smart_ptr_alloc_trace(uint64_t size, sptr_dctor dctor, const char *path, uint64_t line);
extern sptr __smart_ptr_get_trace(sptr ptr, const char *path, uint64_t line);
extern bool __smart_ptr_drop_trace(sptr ptr, const char *path, uint64_t line);

extern uint32_t __cxy_mem_header_refs(void *ptr);

#endif /* CXY_SHARED_RT_H */
