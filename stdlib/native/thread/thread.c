#include "tinythread.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#if !defined(_WIN32)
#include <signal.h>
#endif

typedef struct __cxy_thread_closure {
    void *env;
    int (*fn)(void *);
    void (*dtor)(void *);
} __cxy_thread_closure;

// Provided by the generated program; runs this thread's module finalizers
__attribute__((weak)) extern void __cxy_run_thread_finis(void);

#ifndef CXY_THREAD_CLOSURE_POOL_DISABLE
#ifndef CXY_THREAD_CLOSURE_POOL_CAP
#define CXY_THREAD_CLOSURE_POOL_CAP 64
#endif
#if CXY_THREAD_CLOSURE_POOL_CAP <= 0
#error "CXY_THREAD_CLOSURE_POOL_CAP must be greater than 0"
#endif
#ifndef CXY_THREAD_CLOSURE_SLOT_SIZE
#define CXY_THREAD_CLOSURE_SLOT_SIZE 64
#endif

typedef union __cxy_closure_slot {
    unsigned char data[CXY_THREAD_CLOSURE_SLOT_SIZE];
    union __cxy_closure_slot *next;
    max_align_t _align;
} __cxy_closure_slot;

static __cxy_closure_slot __cxy_cl_slots[CXY_THREAD_CLOSURE_POOL_CAP];
static __cxy_closure_slot *__cxy_cl_free = NULL;
static int __cxy_cl_init = 0;
static unsigned char __cxy_cl_lock = 0;

static inline void __cxy_cl_pause(void) {
#if defined(__x86_64__) || defined(__i386__)
    __asm__ volatile("pause" ::: "memory");
#elif defined(__aarch64__) || defined(__arm__)
    __asm__ volatile("yield" ::: "memory");
#else
    thrd_yield();
#endif
}

static inline void __cxy_cl_acquire(void) {
    for (;;) {
        while (__atomic_load_n(&__cxy_cl_lock, __ATOMIC_RELAXED)) {
            __cxy_cl_pause();
        }
        if (!__atomic_test_and_set(&__cxy_cl_lock, __ATOMIC_ACQUIRE)) {
            return;
        }
    }
}

static inline void __cxy_cl_release(void) {
    __atomic_clear(&__cxy_cl_lock, __ATOMIC_RELEASE);
}

static void *__cxy_cl_alloc(unsigned long size) {
    if (size <= CXY_THREAD_CLOSURE_SLOT_SIZE) {
        __cxy_cl_acquire();
        if (!__cxy_cl_init) {
            for (int i = 0; i + 1 < CXY_THREAD_CLOSURE_POOL_CAP; i++) {
                __cxy_cl_slots[i].next = &__cxy_cl_slots[i + 1];
            }
            __cxy_cl_slots[CXY_THREAD_CLOSURE_POOL_CAP - 1].next = NULL;
            __cxy_cl_free = &__cxy_cl_slots[0];
            __cxy_cl_init = 1;
        }
        __cxy_closure_slot *slot = __cxy_cl_free;
        if (slot) {
            __cxy_cl_free = slot->next;
            __cxy_cl_release();
            return (void *)slot;
        }
        __cxy_cl_release();
    }
    return malloc(size);
}

static void __cxy_cl_free_ptr(void *ptr) {
    uintptr_t p = (uintptr_t)ptr;
    uintptr_t lo = (uintptr_t)&__cxy_cl_slots[0];
    uintptr_t hi = (uintptr_t)&__cxy_cl_slots[CXY_THREAD_CLOSURE_POOL_CAP];
    if (p >= lo && p < hi) {
        __cxy_closure_slot *slot = (__cxy_closure_slot *)ptr;
        __cxy_cl_acquire();
        slot->next = __cxy_cl_free;
        __cxy_cl_free = slot;
        __cxy_cl_release();
        return;
    }
    free(ptr);
}
#else
static void *__cxy_cl_alloc(unsigned long size) { return malloc(size); }
static void __cxy_cl_free_ptr(void *ptr) { free(ptr); }
#endif

static int __cxy_thread_entry(void *arg) {
#if !defined(_WIN32)
    /* Install a per-thread 64 KiB alternate signal stack so stack overflows
     * on worker threads still invoke Cxy's crash handler safely. */
    void *altMem = malloc(65536);
    int hasAlt = 0;
    if (altMem != NULL) {
        stack_t ss;
        ss.ss_sp = altMem;
        ss.ss_size = 65536;
        ss.ss_flags = 0;
        if (sigaltstack(&ss, NULL) == 0)
            hasAlt = 1;
    }
#endif
    __cxy_thread_closure *cl = (__cxy_thread_closure *)arg;
    int res = cl->fn ? cl->fn(cl->env) : 0;
    if (cl->dtor) cl->dtor(cl->env);
    __cxy_cl_free_ptr(arg);
    if (__cxy_run_thread_finis) __cxy_run_thread_finis();
#if !defined(_WIN32)
    if (hasAlt) {
        stack_t dis;
        memset(&dis, 0, sizeof(dis));
        dis.ss_flags = SS_DISABLE;
        (void)sigaltstack(&dis, NULL);
    }
    free(altMem);
#endif
    return res;
}

bool __cxy_thread_launch(thrd_t *hdl, void *closure_struct, unsigned long size) {
    if (!hdl || !closure_struct || size < sizeof(__cxy_thread_closure)) {
        return false;
    }
    void *mem = __cxy_cl_alloc(size);
    if (!mem) return false;
    memcpy(mem, closure_struct, size);
    int status = thrd_create(hdl, __cxy_thread_entry, mem);
    if (status != thrd_success) {
        __cxy_cl_free_ptr(mem);
        return false;
    }
    return true;
}
