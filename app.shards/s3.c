#include "common.h"
static struct cxy_CoroutineScheduler_3108 * __get_scheduler_3149(void);
static Status CoroutineScheduler_fdWaitRead_3143(struct cxy_CoroutineScheduler_3108 * this, int32_t fd, uint64_t timeout);
static struct cxy_CachedStack_3102 * List_pop__CachedStack_3102_3258(struct cxy_List_3253__CachedStack_3102 * this);
static void CoroutineScheduler_op__init_3120(struct cxy_CoroutineScheduler_3108 * this);
static bool CoroutineScheduler_ensureFdCapacity_3141(struct cxy_CoroutineScheduler_3108 * this, int32_t fd);
static void CoroutineScheduler_eventLoopCallback_3126(struct aeEventLoop * loop, __attribute__((unused)) int32_t fd, void * arg, int32_t mask);
static int32_t CoroutineScheduler_suspendInterruptible_3132(struct cxy_CoroutineScheduler_3108 * this);
static void CoroutineScheduler_resumeRaw_3133(struct cxy_CoroutineScheduler_3108 * this, struct cxy_Coroutine_3076 * cr, int64_t res);
static int64_t CoroutineScheduler_suspendInterruptibleRaw_3131(struct cxy_CoroutineScheduler_3108 * this);
static void List_push__Coroutine_3076_3257(struct cxy_List_3253__Coroutine_3076 * this, struct cxy_Coroutine_3076 * item);
static int64_t CoroutineScheduler_suspendRaw_3129(struct cxy_CoroutineScheduler_3108 * this);
static void CoroutineScheduler_eventLoopWait_3124(struct cxy_CoroutineScheduler_3108 * this, int64_t timeout);
static void CoroutineScheduler_finishResume_3137(struct cxy_CoroutineScheduler_3108 * this);
static struct cxy_Coroutine_3076 * List_pop__Coroutine_3076_3258(struct cxy_List_3253__Coroutine_3076 * this);
static void CoroutineScheduler_flushDeferredStack_3121(struct cxy_CoroutineScheduler_3108 * this);
static void CoroutineScheduler_freeStack_3123(struct cxy_CoroutineScheduler_3108 * this, void * ptr);
static void List_push__CachedStack_3102_3257(struct cxy_List_3253__CachedStack_3102 * this, struct cxy_CachedStack_3102 * item);
static void Atomic_op__init__bool_3227(struct cxy_Atomic_3225__bool * this, bool value);

struct cxy_OutputStream_233 * OutputStream_op__lshift__strview_178_243(struct cxy_OutputStream_233 * this, struct cxy_strview_178 * val) {
    struct cxy_OutputStream_233 * __ret = nullptr;
    OutputStream_appendString_236(this, val);
    __ret = this;
    return __ret;
}

void __defaults_init_cxy_strview_178(struct cxy_strview_178 * this) {
    (this)->s = nullptr;
    (this)->_size = 0ULL;
    return;
}

void __dtor_cxy_Vector_2907__CharClass_3588(void * obj) {
    struct cxy_Vector_2907__CharClass_3588 * self = nullptr;
    self = ((struct cxy_Vector_2907__CharClass_3588 *)(obj));
    Vector_op__deinit__CharClass_3588_2916(self);
    return;
}

void __dtor_cxy_GroupNameTable_3599(void * obj) {
    struct cxy_GroupNameTable_3599 * self = nullptr;
    self = ((struct cxy_GroupNameTable_3599 *)(obj));
    __smart_ptr_drop(((void *)((self)->names)));
    return;
}

struct cxy_OutputStream_233 * OutputStream_op__lshift__string_243(struct cxy_OutputStream_233 * this, char * * val) {
    struct cxy_OutputStream_233 * __ret = nullptr;
    OutputStream_appendString_235(this, (*(val)));
    __ret = this;
    return __ret;
}

bool strview_startswith_221(struct cxy_strview_178 * this, struct cxy_strview_178 suffix) {
    bool __ret = 0;
    uint64_t __t0 = 0;
    uint64_t __t1 = 0;
    uint64_t __t2 = 0;
    struct cxy_strview_178 __t3 = {0};
    __t0 = strview_size_203((&(suffix)));
    __t1 = strview_size_203(this);
    if ((__t0) > (__t1)) goto bb_2_if_then; else goto bb_3_if_end;
bb_1_exit: ;
    return __ret;
bb_2_if_then: ;
    __ret = false;
    goto bb_1_exit;
bb_3_if_end: ;
    __t2 = strview_size_203((&(suffix)));
    __t3 = strview_substr_208(this, 0ULL, ((int64_t)(__t2)));
    __ret = strview_op__eq_188((&(__t3)), (&(suffix)));
    goto bb_1_exit;
}

void String_grow_248(struct cxy_String_244 * this, uint64_t growSize) {
    uint64_t v2_maxCap = 0;
    uint64_t v3_newSize = 0;
    void * v4_buf = nullptr;
    uint64_t v5_cap = 0;
    uint64_t v6_halfMax = 0;
    void * v7_tmp = nullptr;
    v2_maxCap = (((~(0ULL))) - (1ULL));
    if ((growSize) > (((v2_maxCap) - ((this)->_size)))) goto bb_2_if_then; else goto bb_3_if_end;
bb_1_exit: ;
    return;
bb_2_if_then: ;
    __cxy_panic("__builtins.cxy", 1426ULL, 13ULL, "string size overflow");
bb_3_if_end: ;
    v3_newSize = max__u64_376((((this)->_size) + (growSize)), 16ULL);
    if (((this)->_data) == (nullptr)) goto bb_4_if_then; else goto bb_5_if_else;
bb_4_if_then: ;
    v4_buf = __alloc_buffer(((v3_newSize) + (1ULL)));
    if ((v4_buf) == (nullptr)) goto bb_7_if_then; else goto bb_8_if_end;
bb_5_if_else: ;
    if (((this)->_capacity) < (v3_newSize)) goto bb_9_if_then; else goto bb_10_if_end;
bb_6_if_end: ;
    goto bb_1_exit;
bb_7_if_then: ;
    __cxy_panic("__builtins.cxy", 1432ULL, 17ULL, "failed to allocate string buffer");
bb_8_if_end: ;
    (this)->_data = ((char *)(v4_buf));
    (this)->_capacity = v3_newSize;
    ((this)->_data)[0LL] = 0;
    goto bb_6_if_end;
bb_9_if_then: ;
    v5_cap = (this)->_capacity;
    if ((v5_cap) == (0ULL)) goto bb_11_if_then; else goto bb_12_if_end;
bb_10_if_end: ;
    goto bb_6_if_end;
bb_11_if_then: ;
    v5_cap = 16ULL;
bb_12_if_end: ;
    v6_halfMax = (((uint64_t)(v2_maxCap)) >> ((uint32_t)(1ULL) & 63U));
bb_13_while_cond: ;
    if ((v5_cap) < (v3_newSize)) goto bb_14_while_body; else goto bb_15_while_end;
bb_14_while_body: ;
    if ((v5_cap) > (v6_halfMax)) goto bb_16_if_then; else goto bb_17_if_end;
bb_15_while_end: ;
    v7_tmp = __realloc_buffer(((void *)((this)->_data)), ((v5_cap) + (1ULL)));
    if ((v7_tmp) == (nullptr)) goto bb_18_if_then; else goto bb_19_if_end;
bb_16_if_then: ;
    v5_cap = v3_newSize;
    goto bb_15_while_end;
bb_17_if_end: ;
    v5_cap = ((uint64_t)((uint64_t)(v5_cap) << ((uint32_t)(1) & 63U)));
    goto bb_13_while_cond;
bb_18_if_then: ;
    __cxy_panic("__builtins.cxy", 1452ULL, 17ULL, "failed to grow string buffer");
bb_19_if_end: ;
    (this)->_data = ((char *)(v7_tmp));
    (this)->_capacity = v5_cap;
    ((this)->_data)[(this)->_size] = 0;
    goto bb_10_if_end;
}

char * __vt_thunk_Exception_what_141_127(void * __p0) {
    return ((char *)(Exception_what_141(__p0)));
}

void __dtor_cxy_Exception_137(void * obj) {
    struct cxy_Exception_137 * self = nullptr;
    self = ((struct cxy_Exception_137 *)(obj));
    Exception_op__deinit_143(self);
    return;
}

void __dtor___cxy_cl_fn_p_void_u64__p_void(struct __cxy_cl_fn_p_void_u64__p_void * self) {
    if (((self)->dtor) != (nullptr)) goto bb_1_if_then; else goto bb_2_exit;
bb_1_if_then: ;
    (self)->dtor((self)->env);
    (self)->env = nullptr;
    (self)->dtor = nullptr;
bb_2_exit: ;
    return;
}

struct __cxy_cl_fn_p_void_u64__p_void __copy___cxy_cl_fn_p_void_u64__p_void(struct __cxy_cl_fn_p_void_u64__p_void * src) {
    if (((src)->dtor) != (nullptr)) goto bb_1_if_then; else goto bb_3_exit;
bb_1_if_then: ;
    if (((src)->env) != (nullptr)) goto bb_2_if_then; else goto bb_3_exit;
bb_2_if_then: ;
    __smart_ptr_get((src)->env);
bb_3_exit: ;
    return (*(src));
}

char * strview_data_204(struct cxy_strview_178 * this) {
    char * __ret = nullptr;
    __ret = ((char *)((this)->s));
    return __ret;
}

void __dtor_cxy_VmScratch_3631(struct cxy_VmScratch_3631 * obj) {
    struct cxy_VmScratch_3631 * self = nullptr;
    self = obj;
    VmScratch_op__deinit_3650(self);
    __smart_ptr_drop(((void *)((self)->bCurr)));
    __smart_ptr_drop(((void *)((self)->bNext)));
    __smart_ptr_drop(((void *)((self)->visited)));
    __smart_ptr_drop(((void *)((self)->bStack)));
    __smart_ptr_drop(((void *)((self)->cCurr)));
    __smart_ptr_drop(((void *)((self)->cNext)));
    __smart_ptr_drop(((void *)((self)->cStack)));
    return;
}

void __defaults_init_cxy_Path_4102(struct cxy_Path_4102 * this) {
    struct cxy_String_244 * __t0 = {0};
    __t0 = ((struct cxy_String_244 *)__mm_alloc(&__ti_cxy_String_244, nullptr));
    (__t0)->__vptr = (&(g_vt_cxy_String_244));
    String_op__init_249(__t0);
    (this)->path = __t0;
    __t0 = nullptr;
    return;
}

struct cxy_OutputStream_233 * OutputStream_op__lshift__i64_243(struct cxy_OutputStream_233 * this, int64_t * val) {
    struct cxy_OutputStream_233 * __ret = nullptr;
    OutputStream_appendSignedInt_237(this, ((int128_t)((*(val)))));
    __ret = this;
    return __ret;
}

void __cxy_closure_env_drop(void * ptr) {
    __smart_ptr_drop(ptr);
    return;
}

bool strview_endswith_220(struct cxy_strview_178 * this, struct cxy_strview_178 suffix) {
    bool __ret = 0;
    uint64_t __t0 = 0;
    uint64_t __t1 = 0;
    uint64_t __t2 = 0;
    uint64_t __t3 = 0;
    struct cxy_strview_178 __t4 = {0};
    __t0 = strview_size_203((&(suffix)));
    __t1 = strview_size_203(this);
    if ((__t0) > (__t1)) goto bb_2_if_then; else goto bb_3_if_end;
bb_1_exit: ;
    return __ret;
bb_2_if_then: ;
    __ret = false;
    goto bb_1_exit;
bb_3_if_end: ;
    __t2 = strview_size_203(this);
    __t3 = strview_size_203((&(suffix)));
    __t4 = strview_substr_208(this, ((__t2) - (__t3)), (-(1LL)));
    __ret = strview_op__eq_188((&(__t4)), (&(suffix)));
    goto bb_1_exit;
}

uint8_t _strviewByte_172(uint8_t * p, uint64_t len, uint64_t idx, bool reverse, bool ignoreCase) {
    uint8_t __ret = 0;
    uint8_t v6_b = 0;
    uint64_t __t0 = 0;
    uint8_t __t1 = 0;
    uint8_t __t2 = 0;
    if (reverse) goto bb_2_tern_then; else goto bb_3_tern_else;
bb_1_exit: ;
    return __ret;
bb_2_tern_then: ;
    __t0 = ((((len) - (1ULL))) - (idx));
    goto bb_4_tern_merge;
bb_3_tern_else: ;
    __t0 = idx;
bb_4_tern_merge: ;
    v6_b = (p)[__t0];
    if (ignoreCase) goto bb_5_tern_then; else goto bb_6_tern_else;
bb_5_tern_then: ;
    __t2 = _asciiLower_170(v6_b);
    __t1 = __t2;
    goto bb_7_tern_merge;
bb_6_tern_else: ;
    __t1 = v6_b;
bb_7_tern_merge: ;
    __ret = __t1;
    goto bb_1_exit;
}

void __dtor___cxy_cl_fn_p_aeEventLoop_4367_i32_p_void_i32__void(struct __cxy_cl_fn_p_aeEventLoop_4367_i32_p_void_i32__void * self) {
    if (((self)->dtor) != (nullptr)) goto bb_1_if_then; else goto bb_2_exit;
bb_1_if_then: ;
    (self)->dtor((self)->env);
    (self)->env = nullptr;
    (self)->dtor = nullptr;
bb_2_exit: ;
    return;
}

struct __cxy_cl_fn_p_aeEventLoop_4367_i32_p_void_i32__void __copy___cxy_cl_fn_p_aeEventLoop_4367_i32_p_void_i32__void(struct __cxy_cl_fn_p_aeEventLoop_4367_i32_p_void_i32__void * src) {
    if (((src)->dtor) != (nullptr)) goto bb_1_if_then; else goto bb_3_exit;
bb_1_if_then: ;
    if (((src)->env) != (nullptr)) goto bb_2_if_then; else goto bb_3_exit;
bb_2_if_then: ;
    __smart_ptr_get((src)->env);
bb_3_exit: ;
    return (*(src));
}

void __defaults_init_cxy_Coroutine_3076(struct cxy_Coroutine_3076 * this) {
    struct cxy_Atomic_3225__i64 __t0 = {0};
    struct cxy_Atomic_3225__bool __t1 = {0};
    struct cxy_Atomic_3225__bool __t2 = {0};
    struct cxy_Atomic_3225__bool __t3 = {0};
    (this)->link = nullptr;
    (this)->scheduler = nullptr;
    (this)->id = (-(1));
    __t0 = ((struct cxy_Atomic_3225__i64){0});
    Atomic_op__init__i64_3227((&(__t0)), 0);
    (this)->result = __t0;
    __t1 = ((struct cxy_Atomic_3225__bool){0});
    Atomic_op__init__bool_3227((&(__t1)), false);
    (this)->ready = __t1;
    (this)->promise = nullptr;
    (this)->name = nullptr;
    (this)->file = nullptr;
    (this)->line = 0ULL;
    (this)->schedId = (-(1));
    (this)->task = nullptr;
    __t2 = ((struct cxy_Atomic_3225__bool){0});
    Atomic_op__init__bool_3227((&(__t2)), false);
    (this)->interruptible = __t2;
    __t3 = ((struct cxy_Atomic_3225__bool){0});
    Atomic_op__init__bool_3227((&(__t3)), false);
    (this)->cancelled = __t3;
    (this)->asanFakeStack = nullptr;
    (this)->stackBottom = nullptr;
    (this)->stackBytes = 0ULL;
    return;
}

void Vector_push__String_244_2917(struct cxy_Vector_2907__String_244 * this, struct cxy_String_244 * item) {
    Vector_grow__String_244_2913(this);
    ((this)->_data)[(this)->_size] = item;
    item = nullptr;
    (((this)->_size)++);
    return;
}

int64_t __now_3162(void) {
    int64_t __ret = 0;
    int64_t __t0 = 0;
    __t0 = aeOsTime();
    __ret = __t0;
    return __ret;
}

void Vector_push__TraceEnvPair_1_2917(struct cxy_Vector_2907__TraceEnvPair_1 * this, struct cxy_TraceEnvPair_1 item) {
    Vector_grow__TraceEnvPair_1_2913(this);
    ((this)->_data)[(this)->_size] = item;
    memset(&item, 0, sizeof(item));
    (((this)->_size)++);
    return;
}

void Vector_clear__p_char_2915(struct cxy_Vector_2907__p_char * this) {
    (this)->_size = 0ULL;
    return;
}

void Vector_op__deinit__CaptureThread_3623_2916(struct cxy_Vector_2907__CaptureThread_3623 * this) {
    Vector_clear__CaptureThread_3623_2915(this);
    if (((this)->_data) != (nullptr)) goto bb_2_if_then; else goto bb_3_if_end;
bb_1_exit: ;
    return;
bb_2_if_then: ;
    __free_buffer(((void *)((this)->_data)));
    (this)->_data = nullptr;
bb_3_if_end: ;
    goto bb_1_exit;
}

uint64_t Vector_size__strview_178_2944(struct cxy_Vector_2907__strview_178 * this) {
    uint64_t __ret = 0;
    uint64_t __t0 = 0;
    if ((((void *)(this))) != (nullptr)) goto bb_2_tern_then; else goto bb_3_tern_else;
bb_1_exit: ;
    return __ret;
bb_2_tern_then: ;
    __t0 = (this)->_size;
    goto bb_4_tern_merge;
bb_3_tern_else: ;
    __t0 = 0ULL;
bb_4_tern_merge: ;
    __ret = __t0;
    goto bb_1_exit;
}

void Vector_clear__BoundsThread_3620_2915(struct cxy_Vector_2907__BoundsThread_3620 * this) {
    (this)->_size = 0ULL;
    return;
}

void Vector_clear__CaptureThread_3623_2915(struct cxy_Vector_2907__CaptureThread_3623 * this) {
    (this)->_size = 0ULL;
    return;
}

void Vector_clear__strview_178_2915(struct cxy_Vector_2907__strview_178 * this) {
    (this)->_size = 0ULL;
    return;
}

void Vector_op__init__bool_2914(struct cxy_Vector_2907__bool * this, uint64_t initialSize) {
    uint64_t v2_es = 0;
    bool __t0 = 0;
    void * __t1 = nullptr;
    (this)->_size = 0ULL;
    (this)->_capacity = initialSize;
    if (((this)->_capacity) > (0ULL)) goto bb_2_if_then; else goto bb_3_if_else;
bb_1_exit: ;
    return;
bb_2_if_then: ;
    v2_es = Vector_elemSize__bool_2912(this);
    if ((v2_es) == (0ULL)) goto bb_6_sc_short; else goto bb_5_sc_rhs;
bb_3_if_else: ;
    (this)->_data = nullptr;
bb_4_if_end: ;
    goto bb_1_exit;
bb_5_sc_rhs: ;
    __t0 = (((this)->_capacity) <= (__cxy_udiv64(((~(0ULL))), (v2_es), "stdlib/vector.cxy", 53ULL)));
    goto bb_7_sc_merge;
bb_6_sc_short: ;
    __t0 = true;
bb_7_sc_merge: ;
    __cxy_assert(__t0, "stdlib/vector.cxy", 59ULL, 13ULL);
    __t1 = __calloc_buffer(((v2_es) * ((this)->_capacity)));
    (this)->_data = ((bool *)(__t1));
    if ((v2_es) > (0ULL)) goto bb_8_if_then; else goto bb_9_if_end;
bb_8_if_then: ;
    __cxy_assert((((this)->_data) != (nullptr)), "stdlib/vector.cxy", 62ULL, 17ULL);
bb_9_if_end: ;
    goto bb_4_if_end;
}

void Vector_push__bool_2917(struct cxy_Vector_2907__bool * this, bool item) {
    Vector_grow__bool_2913(this);
    ((this)->_data)[(this)->_size] = item;
    (((this)->_size)++);
    return;
}

void Vector_push__i32_2917(struct cxy_Vector_2907__i32 * this, int32_t item) {
    Vector_grow__i32_2913(this);
    ((this)->_data)[(this)->_size] = item;
    (((this)->_size)++);
    return;
}

bool Vector_empty__i32_2945(struct cxy_Vector_2907__i32 * this) {
    bool __ret = 0;
    bool __t0 = 0;
    if ((((void *)(this))) != (nullptr)) goto bb_2_tern_then; else goto bb_3_tern_else;
bb_1_exit: ;
    return __ret;
bb_2_tern_then: ;
    __t0 = (((this)->_size) == (0ULL));
    goto bb_4_tern_merge;
bb_3_tern_else: ;
    __t0 = true;
bb_4_tern_merge: ;
    __ret = __t0;
    goto bb_1_exit;
}

uint8_t asciiToLower_3731(uint8_t b) {
    uint8_t __ret = 0;
    bool __t0 = 0;
    if ((b) >= (65ULL)) goto bb_4_sc_rhs; else goto bb_5_sc_short;
bb_1_exit: ;
    return __ret;
bb_2_if_then: ;
    __ret = ((b) + (((97ULL) - (65ULL))));
    goto bb_1_exit;
bb_3_if_end: ;
    __ret = b;
    goto bb_1_exit;
bb_4_sc_rhs: ;
    __t0 = ((b) <= (90ULL));
    goto bb_6_sc_merge;
bb_5_sc_short: ;
    __t0 = false;
bb_6_sc_merge: ;
    if (__t0) goto bb_2_if_then; else goto bb_3_if_end;
}

struct cxy_Inst_3582 * Vector_op__idx__Inst_3582_2925(struct cxy_Vector_2907__Inst_3582 * this, int32_t index) {
    struct cxy_Inst_3582 * __ret = nullptr;
    bool __t0 = 0;
    if ((index) >= (0)) goto bb_2_sc_rhs; else goto bb_3_sc_short;
bb_1_exit: ;
    return __ret;
bb_2_sc_rhs: ;
    __t0 = ((((uint64_t)(index))) < ((this)->_size));
    goto bb_4_sc_merge;
bb_3_sc_short: ;
    __t0 = false;
bb_4_sc_merge: ;
    __cxy_check(__t0, "stdlib/vector.cxy", 191ULL, 9ULL);
    __ret = (&(((this)->_data)[index]));
    goto bb_1_exit;
}

struct cxy_BoundsThread_3620 * Vector_op__idx__BoundsThread_3620_2923(struct cxy_Vector_2907__BoundsThread_3620 * this, int32_t index) {
    struct cxy_BoundsThread_3620 * __ret = nullptr;
    bool __t0 = 0;
    if ((index) >= (0)) goto bb_2_sc_rhs; else goto bb_3_sc_short;
bb_1_exit: ;
    return __ret;
bb_2_sc_rhs: ;
    __t0 = ((((uint64_t)(index))) < ((this)->_size));
    goto bb_4_sc_merge;
bb_3_sc_short: ;
    __t0 = false;
bb_4_sc_merge: ;
    __cxy_check(__t0, "stdlib/vector.cxy", 176ULL, 9ULL);
    __ret = (&(((this)->_data)[index]));
    goto bb_1_exit;
}

void Vector_op__idx_assign__u32_2926(struct cxy_Vector_2907__u32 * this, int32_t index, uint32_t value) {
    bool __t0 = 0;
    if ((index) >= (0)) goto bb_2_sc_rhs; else goto bb_3_sc_short;
bb_1_exit: ;
    return;
bb_2_sc_rhs: ;
    __t0 = ((((uint64_t)(index))) < ((this)->_size));
    goto bb_4_sc_merge;
bb_3_sc_short: ;
    __t0 = false;
bb_4_sc_merge: ;
    __cxy_check(__t0, "stdlib/vector.cxy", 197ULL, 9ULL);
    ((this)->_data)[index] = value;
    goto bb_1_exit;
}

Status __fdWaitRead_3163(int32_t fd, uint64_t timeout) {
    Status __ret = 0;
    struct cxy_CoroutineScheduler_3108 * __t0 = nullptr;
    Status __t1 = 0;
    __t0 = __mm_ref(__get_scheduler_3149(), "stdlib/coro.cxy", 1128ULL);
    __t1 = CoroutineScheduler_fdWaitRead_3143(((struct cxy_CoroutineScheduler_3108 *)(__t0)), fd, timeout);
    __ret = __t1;
    return __ret;
}

uint64_t Vector_elemSize__BoundsThread_3620_2912(struct cxy_Vector_2907__BoundsThread_3620 * this) {
    uint64_t __ret = 0;
    __ret = sizeof(struct cxy_BoundsThread_3620);
    return __ret;
}

void Vector_push__ClosureFrame_3626_2917(struct cxy_Vector_2907__ClosureFrame_3626 * this, struct cxy_ClosureFrame_3626 item) {
    Vector_grow__ClosureFrame_3626_2913(this);
    ((this)->_data)[(this)->_size] = item;
    (((this)->_size)++);
    return;
}

bool Vector_empty__ClosureFrame_3626_2945(struct cxy_Vector_2907__ClosureFrame_3626 * this) {
    bool __ret = 0;
    bool __t0 = 0;
    if ((((void *)(this))) != (nullptr)) goto bb_2_tern_then; else goto bb_3_tern_else;
bb_1_exit: ;
    return __ret;
bb_2_tern_then: ;
    __t0 = (((this)->_size) == (0ULL));
    goto bb_4_tern_merge;
bb_3_tern_else: ;
    __t0 = true;
bb_4_tern_merge: ;
    __ret = __t0;
    goto bb_1_exit;
}

void CoroutineScheduler_op__deinit_3147(struct cxy_CoroutineScheduler_3108 * this) {
    void * v1_base = nullptr;
    struct cxy_CachedStack_3102 * v2_slot = nullptr;
    void * v3_base = nullptr;
    if (((this)->pendingFreeStack) != (nullptr)) goto bb_2_if_then; else goto bb_3_if_end;
bb_1_exit: ;
    return;
bb_2_if_then: ;
    v1_base = ((void *)(((((uint8_t *)((this)->pendingFreeStack))) + ((-(g_stackSize_3098))))));
    munmap(v1_base, g_stackSize_3098);
    (this)->pendingFreeStack = nullptr;
bb_3_if_end: ;
bb_4_while_cond: ;
    if (true) goto bb_5_while_body; else goto bb_6_while_end;
bb_5_while_body: ;
    v2_slot = List_pop__CachedStack_3102_3258((&((this)->stacks)));
    if ((v2_slot) == (nullptr)) goto bb_7_if_then; else goto bb_8_if_end;
bb_6_while_end: ;
    if (((this)->eventLoop) != (nullptr)) goto bb_9_if_then; else goto bb_10_if_end;
bb_7_if_then: ;
    goto bb_6_while_end;
bb_8_if_end: ;
    v3_base = ((void *)(((((uint8_t *)(v2_slot))) + ((-(g_SysConfPageSize_371))))));
    munmap(v3_base, g_stackSize_3098);
    goto bb_4_while_cond;
bb_9_if_then: ;
    aeDeleteEventLoop((this)->eventLoop);
    (this)->eventLoop = nullptr;
bb_10_if_end: ;
    goto bb_1_exit;
}

static inline struct cxy_CoroutineScheduler_3108 * __get_scheduler_3149(void) {
    struct cxy_CoroutineScheduler_3108 * __ret = nullptr;
    struct cxy_CoroutineScheduler_3108 * __t0 = {0};
    struct cxy_CoroutineScheduler_3108 * * __t1 = nullptr;
    struct cxy_CoroutineScheduler_3108 * * __t2 = nullptr;
    struct cxy_CoroutineScheduler_3108 * __t3 = {0};
    struct cxy_CoroutineScheduler_3108 * __t4 = {0};
    if (__builtin_expect(!!((!(((g___cxy_coro_scheduler_3148) != (nullptr))))), 0)) goto bb_2_if_then; else goto bb_3_if_end;
bb_1_exit: ;
    return __ret;
bb_2_if_then: ;
    __t0 = ((struct cxy_CoroutineScheduler_3108 *)__mm_alloc(&__ti_cxy_CoroutineScheduler_3108, nullptr));
    (__t0)->__vptr = (&(g_vt_cxy_CoroutineScheduler_3108));
    __defaults_init_cxy_CoroutineScheduler_3108(__t0);
    CoroutineScheduler_op__init_3120(__t0);
    __t2 = (&(g___cxy_coro_scheduler_3148));
    __t3 = __t0;
    __t0 = nullptr;
    __t4 = (*(__t2));
    (*(__t2)) = __t3;
    __t3 = nullptr;
    __smart_ptr_drop((sptr)__t4);
bb_3_if_end: ;
    __t1 = (&(g___cxy_coro_scheduler_3148));
    __cxy_opt_unwrap_check(((uint32_t)((((*(__t1))) != (nullptr)))), "stdlib/coro.cxy", 1045ULL);
    __ret = (*(__t1));
    goto bb_1_exit;
}

static Status CoroutineScheduler_fdWaitRead_3143(struct cxy_CoroutineScheduler_3108 * this, int32_t fd, uint64_t timeout) {
    Status __ret = 0;
    bool __t0 = 0;
    Status v5_status = 0;
    int32_t v6_result = 0;
    __t0 = CoroutineScheduler_ensureFdCapacity_3141(this, fd);
    if (!(__t0)) goto bb_2_if_then; else goto bb_3_if_end;
bb_1_exit: ;
    return __ret;
bb_2_if_then: ;
    __ret = -1;
    goto bb_1_exit;
bb_3_if_end: ;
    v5_status = aeCreateFileEvent((this)->eventLoop, fd, 1, CoroutineScheduler_eventLoopCallback_3126, ((void *)((this)->running)), timeout);
    if ((v5_status) == (0)) goto bb_4_if_then; else goto bb_5_if_end;
bb_4_if_then: ;
    v6_result = CoroutineScheduler_suspendInterruptible_3132(this);
    aeDeleteFileEvent((this)->eventLoop, fd, 1);
    __ret = v6_result;
    goto bb_1_exit;
bb_5_if_end: ;
    __ret = v5_status;
    goto bb_1_exit;
}

static struct cxy_CachedStack_3102 * List_pop__CachedStack_3102_3258(struct cxy_List_3253__CachedStack_3102 * this) {
    struct cxy_CachedStack_3102 * __ret = nullptr;
    struct cxy_CachedStack_3102 * v2_item = nullptr;
    v2_item = (this)->_head;
    if (((this)->_head) != (nullptr)) goto bb_2_if_then; else goto bb_3_if_end;
bb_1_exit: ;
    return __ret;
bb_2_if_then: ;
    (((this)->count)--);
    (this)->_head = ((this)->_head)->link;
    if (((this)->_head) == (nullptr)) goto bb_4_if_then; else goto bb_5_if_end;
bb_3_if_end: ;
    __ret = v2_item;
    goto bb_1_exit;
bb_4_if_then: ;
    (this)->_tail = nullptr;
bb_5_if_end: ;
    (v2_item)->link = nullptr;
    goto bb_3_if_end;
}

static void CoroutineScheduler_op__init_3120(struct cxy_CoroutineScheduler_3108 * this) {
    (this)->id = Atomic_fetchAdd__i32_3238((&(g___cxy_coro_sched_id_gen_3101)), 1, 5);
    snprintf(((char *)((&(((this)->mainName)[0LL])))), 32, "main-%d", (this)->id);
    ((this)->main).name = ((char *)((&(((this)->mainName)[0LL]))));
    ((this)->main).id = 0;
    ((this)->main).schedId = (this)->id;
    ((this)->main).scheduler = ((void *)(this));
    (this)->running = (&((this)->main));
    (this)->eventLoop = aeCreateEventLoop(((void *)(this)), 1024);
    __cxy_assert((((this)->eventLoop) != (nullptr)), "stdlib/coro.cxy", 563ULL, 9ULL);
    return;
}

static bool CoroutineScheduler_ensureFdCapacity_3141(struct cxy_CoroutineScheduler_3108 * this, int32_t fd) {
    bool __ret = 0;
    int32_t v3_newSize = 0;
    int32_t __t0 = 0;
    if ((fd) < (0)) goto bb_2_if_then; else goto bb_3_if_end;
bb_1_exit: ;
    return __ret;
bb_2_if_then: ;
    __ret = false;
    goto bb_1_exit;
bb_3_if_end: ;
    if ((fd) >= (((this)->eventLoop)->setsize)) goto bb_4_if_then; else goto bb_5_if_end;
bb_4_if_then: ;
    v3_newSize = ((this)->eventLoop)->setsize;
    if ((v3_newSize) < (1024)) goto bb_6_if_then; else goto bb_7_if_end;
bb_5_if_end: ;
    __ret = true;
    goto bb_1_exit;
bb_6_if_then: ;
    v3_newSize = 1024;
bb_7_if_end: ;
bb_8_while_cond: ;
    if ((v3_newSize) <= (fd)) goto bb_9_while_body; else goto bb_10_while_end;
bb_9_while_body: ;
    if ((v3_newSize) > (1073741823)) goto bb_11_if_then; else goto bb_12_if_end;
bb_10_while_end: ;
    __t0 = aeResizeSetSize((this)->eventLoop, v3_newSize);
    if ((__t0) != (0)) goto bb_13_if_then; else goto bb_14_if_end;
bb_11_if_then: ;
    v3_newSize = ((fd) + (1));
    goto bb_10_while_end;
bb_12_if_end: ;
    v3_newSize = ((v3_newSize) * (2));
    goto bb_8_while_cond;
bb_13_if_then: ;
    __ret = false;
    goto bb_1_exit;
bb_14_if_end: ;
    goto bb_5_if_end;
}

static void CoroutineScheduler_eventLoopCallback_3126(struct aeEventLoop * loop, __attribute__((unused)) int32_t fd, void * arg, int32_t mask) {
    struct cxy_CoroutineScheduler_3108 * v4_scheduler = nullptr;
    struct cxy_Coroutine_3076 * v5_cr = nullptr;
    v4_scheduler = ((struct cxy_CoroutineScheduler_3108 *)((loop)->context));
    v5_cr = ((struct cxy_Coroutine_3076 *)(arg));
    CoroutineScheduler_resumeRaw_3133(((struct cxy_CoroutineScheduler_3108 *)(v4_scheduler)), v5_cr, ((int64_t)(mask)));
    return;
}

static inline int32_t CoroutineScheduler_suspendInterruptible_3132(struct cxy_CoroutineScheduler_3108 * this) {
    int32_t __ret = 0;
    int64_t __t0 = 0;
    __t0 = CoroutineScheduler_suspendInterruptibleRaw_3131(this);
    __ret = ((int32_t)(__t0));
    return __ret;
}

static void CoroutineScheduler_resumeRaw_3133(struct cxy_CoroutineScheduler_3108 * this, struct cxy_Coroutine_3076 * cr, int64_t res) {
    bool __t0 = 0;
    __t0 = Atomic_exchange__bool_3231((&((cr)->ready)), true, 4);
    if (__t0) goto bb_2_if_then; else goto bb_3_if_end;
bb_1_exit: ;
    return;
bb_2_if_then: ;
    goto bb_1_exit;
bb_3_if_end: ;
    Atomic_store__i64_3230((&((cr)->result)), res, 3);
    List_push__Coroutine_3076_3257((&((this)->ready)), cr);
    goto bb_1_exit;
}

static int64_t CoroutineScheduler_suspendInterruptibleRaw_3131(struct cxy_CoroutineScheduler_3108 * this) {
    int64_t __ret = 0;
    struct cxy_Coroutine_3076 * v2_cr = nullptr;
    bool __t0 = 0;
    bool __t1 = 0;
    bool __t2 = 0;
    int64_t v6_result = 0;
    v2_cr = (this)->running;
    __t1 = Atomic_load__bool_3229((&((v2_cr)->cancelled)), 2);
    if (__t1) goto bb_4_sc_rhs; else goto bb_5_sc_short;
bb_1_exit: ;
    return __ret;
bb_2_if_then: ;
    Atomic_store__i64_3230((&((v2_cr)->result)), ((int64_t)(-2)), 3);
    __ret = ((int64_t)(-2));
    goto bb_1_exit;
bb_3_if_end: ;
    Atomic_store__bool_3230((&((v2_cr)->interruptible)), true, 3);
    v6_result = CoroutineScheduler_suspendRaw_3129(this);
    Atomic_store__bool_3230((&((v2_cr)->interruptible)), false, 3);
    __ret = v6_result;
    goto bb_1_exit;
bb_4_sc_rhs: ;
    __t2 = Atomic_load__bool_3229((&((v2_cr)->ready)), 2);
    __t0 = (!(__t2));
    goto bb_6_sc_merge;
bb_5_sc_short: ;
    __t0 = false;
bb_6_sc_merge: ;
    if (__t0) goto bb_2_if_then; else goto bb_3_if_end;
}

static void List_push__Coroutine_3076_3257(struct cxy_List_3253__Coroutine_3076 * this, struct cxy_Coroutine_3076 * item) {
    bool __t0 = 0;
    bool __t1 = 0;
    if ((item) != (nullptr)) goto bb_2_sc_rhs; else goto bb_3_sc_short;
bb_1_exit: ;
    return;
bb_2_sc_rhs: ;
    __t1 = (((item)->link) == (nullptr));
    goto bb_4_sc_merge;
bb_3_sc_short: ;
    __t1 = false;
bb_4_sc_merge: ;
    if (__t1) goto bb_5_sc_rhs; else goto bb_6_sc_short;
bb_5_sc_rhs: ;
    __t0 = (((this)->_tail) != (item));
    goto bb_7_sc_merge;
bb_6_sc_short: ;
    __t0 = false;
bb_7_sc_merge: ;
    __cxy_assert(__t0, "stdlib/list.cxy", 18ULL, 9ULL);
    if (((this)->_head) == (nullptr)) goto bb_8_if_then; else goto bb_9_if_else;
bb_8_if_then: ;
    (this)->_head = item;
    goto bb_10_if_end;
bb_9_if_else: ;
    ((this)->_tail)->link = item;
bb_10_if_end: ;
    (((this)->count)++);
    (this)->_tail = item;
    goto bb_1_exit;
}

__attribute__((noinline)) static int64_t CoroutineScheduler_suspendRaw_3129(struct cxy_CoroutineScheduler_3108 * this) {
    int64_t __ret = 0;
    struct cxy_Coroutine_3076 * v2_prev = nullptr;
    register volatile int64_t v3_ret __asm__("x0");
    int64_t __t0 = 0;
    int64_t __t1 = 0;
    struct cxy_Coroutine_3076 * v6_coro = nullptr;
    bool __t2 = 0;
    void * * v8_savePtr = nullptr;
    void * * __t3 = nullptr;
    if (((this)->counter) >= (103)) goto bb_2_if_then; else goto bb_3_if_end;
bb_1_exit: ;
    return __ret;
bb_2_if_then: ;
    CoroutineScheduler_eventLoopWait_3124(this, 0);
    (this)->counter = 0;
bb_3_if_end: ;
    v2_prev = (this)->running;
    if (((this)->running) != (nullptr)) goto bb_4_if_then; else goto bb_5_if_end;
bb_4_if_then: ;
    v3_ret = 0;
    __asm__ __volatile__("adr x17, LJMPRET%=\nmov %0, #0\nmov x16, %1\nmov x2, sp\nstp x17, x2, [x16]\nstp x19, x20, [x16, #16]\nstp x21, x22, [x16, #32]\nstp x23, x24, [x16, #48]\nstp x25, x26, [x16, #64]\nstp x27, x28, [x16, #80]\nstp x29, x30, [x16, #96]\nstp d8,  d9,  [x16, #112]\nstp d10, d11, [x16, #128]\nstp d12, d13, [x16, #144]\nstp d14, d15, [x16, #160]\nLJMPRET%=:"
        :"=&r" (v3_ret)
        :"r" ((&(((this)->running)->ctx)))
        :"memory", "cc", "x1", "x2", "x3", "x4", "x5", "x6", "x7", "x8", "x9", "x10", "x11", "x12", "x13", "x14", "x15", "x16", "x17", "v0", "v1", "v2", "v3", "v4", "v5", "v6", "v7", "v16", "v17", "v18", "v19", "v20", "v21", "v22", "v23", "v24", "v25", "v26", "v27", "v28", "v29", "v30", "v31");
    __t0 = v3_ret;
    if (__t0) goto bb_6_if_then; else goto bb_7_if_end;
bb_5_if_end: ;
    goto bb_8_while_cond;
bb_6_if_then: ;
    CoroutineScheduler_finishResume_3137(this);
    __t1 = Atomic_load__i64_3229((&(((this)->running)->result)), 2);
    __ret = __t1;
    goto bb_1_exit;
bb_7_if_end: ;
    goto bb_5_if_end;
bb_8_while_cond: ;
    if (true) goto bb_9_while_body; else goto bb_10_while_end;
bb_9_while_body: ;
    v6_coro = List_pop__Coroutine_3076_3258((&((this)->ready)));
    if ((v6_coro) != (nullptr)) goto bb_11_if_then; else goto bb_12_if_end;
bb_10_while_end: ;
    __ret = 0LL;
    goto bb_1_exit;
bb_11_if_then: ;
    (((this)->counter)++);
    Atomic_store__bool_3230((&((v6_coro)->interruptible)), false, 3);
    __t2 = Atomic_load__bool_3229((&((v6_coro)->ready)), 2);
    __cxy_assert(__t2, "stdlib/coro.cxy", 714ULL, 17ULL);
    Atomic_store__bool_3230((&((v6_coro)->ready)), false, 3);
    (this)->running = v6_coro;
    if ((v2_prev) != (nullptr)) goto bb_13_tern_then; else goto bb_14_tern_else;
bb_12_if_end: ;
    CoroutineScheduler_eventLoopWait_3124(this, (-(1LL)));
    (this)->counter = 0;
    goto bb_8_while_cond;
bb_13_tern_then: ;
    __t3 = (&((v2_prev)->asanFakeStack));
    goto bb_15_tern_merge;
bb_14_tern_else: ;
    __t3 = nullptr;
bb_15_tern_merge: ;
    v8_savePtr = __t3;
    __cxy_asan_start_switch(v8_savePtr, (v6_coro)->stackBottom, (v6_coro)->stackBytes);
    __asm__ __volatile__("mov x16, %0\nldp x17, x2, [x16]\nmov sp, x2\nldp x19, x20, [x16, #16]\nldp x21, x22, [x16, #32]\nldp x23, x24, [x16, #48]\nldp x25, x26, [x16, #64]\nldp x27, x28, [x16, #80]\nldp x29, x30, [x16, #96]\nldp d8,  d9,  [x16, #112]\nldp d10, d11, [x16, #128]\nldp d12, d13, [x16, #144]\nldp d14, d15, [x16, #160]\nmov x0, #1\nbr x17" :
        :"r" ((&((v6_coro)->ctx)))
        :"memory");
    goto bb_12_if_end;
}

static inline void CoroutineScheduler_eventLoopWait_3124(struct cxy_CoroutineScheduler_3108 * this, int64_t timeout) {
    aeProcessEvents((this)->eventLoop, ((1) | (2)), timeout);
    return;
}

static void CoroutineScheduler_finishResume_3137(struct cxy_CoroutineScheduler_3108 * this) {
    if (((this)->running) != (nullptr)) goto bb_2_if_then; else goto bb_3_if_end;
bb_1_exit: ;
    return;
bb_2_if_then: ;
    __cxy_asan_finish_switch(((this)->running)->asanFakeStack, nullptr, nullptr);
bb_3_if_end: ;
    CoroutineScheduler_flushDeferredStack_3121(this);
    goto bb_1_exit;
}

static struct cxy_Coroutine_3076 * List_pop__Coroutine_3076_3258(struct cxy_List_3253__Coroutine_3076 * this) {
    struct cxy_Coroutine_3076 * __ret = nullptr;
    struct cxy_Coroutine_3076 * v2_item = nullptr;
    v2_item = (this)->_head;
    if (((this)->_head) != (nullptr)) goto bb_2_if_then; else goto bb_3_if_end;
bb_1_exit: ;
    return __ret;
bb_2_if_then: ;
    (((this)->count)--);
    (this)->_head = ((this)->_head)->link;
    if (((this)->_head) == (nullptr)) goto bb_4_if_then; else goto bb_5_if_end;
bb_3_if_end: ;
    __ret = v2_item;
    goto bb_1_exit;
bb_4_if_then: ;
    (this)->_tail = nullptr;
bb_5_if_end: ;
    (v2_item)->link = nullptr;
    goto bb_3_if_end;
}

static void CoroutineScheduler_flushDeferredStack_3121(struct cxy_CoroutineScheduler_3108 * this) {
    void * v1_old = nullptr;
    if (((this)->pendingFreeStack) != (nullptr)) goto bb_2_if_then; else goto bb_3_if_end;
bb_1_exit: ;
    return;
bb_2_if_then: ;
    v1_old = (this)->pendingFreeStack;
    (this)->pendingFreeStack = nullptr;
    CoroutineScheduler_freeStack_3123(this, v1_old);
bb_3_if_end: ;
    goto bb_1_exit;
}

static void CoroutineScheduler_freeStack_3123(struct cxy_CoroutineScheduler_3108 * this, void * ptr) {
    uint8_t * v2_base = nullptr;
    struct cxy_CachedStack_3102 * v3_slot = nullptr;
    v2_base = ((((uint8_t *)(ptr))) + ((-(g_stackSize_3098))));
    if ((((this)->stacks).count) >= (32ULL)) goto bb_2_if_then; else goto bb_3_if_else;
bb_1_exit: ;
    return;
bb_2_if_then: ;
    munmap(((void *)(v2_base)), g_stackSize_3098);
    goto bb_4_if_end;
bb_3_if_else: ;
    v3_slot = ((struct cxy_CachedStack_3102 *)(((v2_base) + (g_SysConfPageSize_371))));
    (v3_slot)->link = nullptr;
    List_push__CachedStack_3102_3257((&((this)->stacks)), v3_slot);
bb_4_if_end: ;
    goto bb_1_exit;
}

static void List_push__CachedStack_3102_3257(struct cxy_List_3253__CachedStack_3102 * this, struct cxy_CachedStack_3102 * item) {
    bool __t0 = 0;
    bool __t1 = 0;
    if ((item) != (nullptr)) goto bb_2_sc_rhs; else goto bb_3_sc_short;
bb_1_exit: ;
    return;
bb_2_sc_rhs: ;
    __t1 = (((item)->link) == (nullptr));
    goto bb_4_sc_merge;
bb_3_sc_short: ;
    __t1 = false;
bb_4_sc_merge: ;
    if (__t1) goto bb_5_sc_rhs; else goto bb_6_sc_short;
bb_5_sc_rhs: ;
    __t0 = (((this)->_tail) != (item));
    goto bb_7_sc_merge;
bb_6_sc_short: ;
    __t0 = false;
bb_7_sc_merge: ;
    __cxy_assert(__t0, "stdlib/list.cxy", 18ULL, 9ULL);
    if (((this)->_head) == (nullptr)) goto bb_8_if_then; else goto bb_9_if_else;
bb_8_if_then: ;
    (this)->_head = item;
    goto bb_10_if_end;
bb_9_if_else: ;
    ((this)->_tail)->link = item;
bb_10_if_end: ;
    (((this)->count)++);
    (this)->_tail = item;
    goto bb_1_exit;
}

void Coroutine_op__init_3094(struct cxy_Coroutine_3076 * this, char * name, int32_t id) {
    (this)->name = name;
    (this)->id = id;
    return;
}

static inline void Atomic_op__init__bool_3227(struct cxy_Atomic_3225__bool * this, bool value) {
    (this)->_value = value;
    return;
}

uint64_t stackAlign_3096(uint64_t size, uint64_t align) {
    uint64_t __ret = 0;
    __ret = ((((((size) + (((align) - (1ULL))))) & ((~(((align) - (1ULL))))))) + (align));
    return __ret;
}

#if defined(__clang__)
#pragma clang diagnostic pop
#elif defined(__GNUC__)
#pragma GCC diagnostic pop
#else
#error "Unsupported compiler"
#endif

