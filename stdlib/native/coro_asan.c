#include <stddef.h>
#include <stdint.h>

#if defined(__SANITIZE_ADDRESS__)
#define CXY_ASAN_FIBERS 1
#elif defined(__has_feature)
#if __has_feature(address_sanitizer)
#define CXY_ASAN_FIBERS 1
#endif
#endif

#if defined(CXY_ASAN_FIBERS)
extern void __sanitizer_start_switch_fiber(void **fake_stack_save, const void *bottom, size_t size);
extern void __sanitizer_finish_switch_fiber(void *fake_stack_save, const void **bottom_old, size_t *size_old);
extern void __asan_handle_no_return(void);

void __cxy_asan_start_switch(void **fake_save, const void *bottom, uint64_t size)
{
    __asan_handle_no_return();
    __sanitizer_start_switch_fiber(fake_save, bottom, (size_t)size);
}

void __cxy_asan_finish_switch(void *fake_save, const void **bottom_old, uint64_t *size_old)
{
    size_t sz = 0;
    __sanitizer_finish_switch_fiber(fake_save, bottom_old, size_old ? &sz : NULL);
    if (size_old)
        *size_old = (uint64_t)sz;
    __asan_handle_no_return();
}
#else
void __cxy_asan_start_switch(void **fake_save, const void *bottom, uint64_t size)
{
    (void)fake_save;
    (void)bottom;
    (void)size;
}

void __cxy_asan_finish_switch(void *fake_save, const void **bottom_old, uint64_t *size_old)
{
    (void)fake_save;
    (void)bottom_old;
    (void)size_old;
}
#endif
