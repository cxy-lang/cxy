#include "common.h"
static void __cxy_init_g_21(void);
static void __cxy_init_g_29(void);

void __dtor_cxy_String_244(void * obj) {
    struct cxy_String_244 * self = nullptr;
    self = ((struct cxy_String_244 *)(obj));
    String_op__deinit_254(self);
    return;
}

void __dtor_cxy_TraceEnvPair_1(struct cxy_TraceEnvPair_1 * obj) {
    struct cxy_TraceEnvPair_1 * self = nullptr;
    self = obj;
    __smart_ptr_drop(((void *)((self)->key)));
    __smart_ptr_drop(((void *)((self)->value)));
    return;
}

struct cxy_TraceEnvPair_1 __copy_cxy_TraceEnvPair_1(struct cxy_TraceEnvPair_1 * src) {
    struct cxy_TraceEnvPair_1 res = {0};
    res = (*(src));
    (res).key = ((struct cxy_String_244 *)__smart_ptr_get((sptr)((src)->key)));
    (res).value = ((struct cxy_String_244 *)__smart_ptr_get((sptr)((src)->value)));
    return res;
}

bool String_empty_300(struct cxy_String_244 * this) {
    bool __ret = 0;
    bool __t0 = 0;
    if ((this) == (nullptr)) goto bb_3_sc_short; else goto bb_2_sc_rhs;
bb_1_exit: ;
    return __ret;
bb_2_sc_rhs: ;
    __t0 = (((this)->_size) == (0ULL));
    goto bb_4_sc_merge;
bb_3_sc_short: ;
    __t0 = true;
bb_4_sc_merge: ;
    __ret = __t0;
    goto bb_1_exit;
}

void __dtor___cxy_cl_fn_p_void_p_char_u64__bool(struct __cxy_cl_fn_p_void_p_char_u64__bool * self) {
    if (((self)->dtor) != (nullptr)) goto bb_1_if_then; else goto bb_2_exit;
bb_1_if_then: ;
    (self)->dtor((self)->env);
    (self)->env = nullptr;
    (self)->dtor = nullptr;
bb_2_exit: ;
    return;
}

struct __cxy_cl_fn_p_void_p_char_u64__bool __copy___cxy_cl_fn_p_void_p_char_u64__bool(struct __cxy_cl_fn_p_void_p_char_u64__bool * src) {
    if (((src)->dtor) != (nullptr)) goto bb_1_if_then; else goto bb_3_exit;
bb_1_if_then: ;
    if (((src)->env) != (nullptr)) goto bb_2_if_then; else goto bb_3_exit;
bb_2_if_then: ;
    __smart_ptr_get((src)->env);
bb_3_exit: ;
    return (*(src));
}

void __dtor_cxy_RegexError_3553(void * obj) {
    struct cxy_RegexError_3553 * self = nullptr;
    self = ((struct cxy_RegexError_3553 *)(obj));
    __dtor_cxy_Exception_137(((void *)(self)));
    __smart_ptr_drop(((void *)((self)->msg)));
    return;
}

void __defaults_init_cxy_Regex_3681(struct cxy_Regex_3681 * this) {
    (this)->_groupNames = nullptr;
    (this)->_hasStartSet = false;
    (this)->_startSet = ((struct cxy_CharClass_3588){0});
    (this)->_isOnePass = false;
    (this)->_onePassInitPc = 0;
    (this)->_onePassInitMask = 0ULL;
    (this)->_onePassTable = nullptr;
    (this)->_onePassMatchMask = nullptr;
    return;
}

void String_op__init_249(struct cxy_String_244 * this) {
    return;
}

void __dtor_cxy_Vector_2907__i32(void * obj) {
    struct cxy_Vector_2907__i32 * self = nullptr;
    self = ((struct cxy_Vector_2907__i32 *)(obj));
    Vector_op__deinit__i32_2916(self);
    return;
}

void __dtor_cxy_Vector_2907__ClosureFrame_3626(void * obj) {
    struct cxy_Vector_2907__ClosureFrame_3626 * self = nullptr;
    self = ((struct cxy_Vector_2907__ClosureFrame_3626 *)(obj));
    Vector_op__deinit__ClosureFrame_3626_2916(self);
    return;
}

void __dtor_cxy_Vector_2907__Span_3592(void * obj) {
    struct cxy_Vector_2907__Span_3592 * self = nullptr;
    self = ((struct cxy_Vector_2907__Span_3592 *)(obj));
    Vector_op__deinit__Span_3592_2916(self);
    return;
}

void OutputStream_appendChar_240(struct cxy_OutputStream_233 * this, uint32_t ch) {
    uint32_t v2_cp = 0;
    bool __t0 = 0;
    bool __t1 = 0;
    char v5_data[5] = {0};
    uint64_t v6_size = 0;
    v2_cp = ch;
    if ((v2_cp) >= ((uint32_t)(55296))) goto bb_4_sc_rhs; else goto bb_5_sc_short;
bb_1_exit: ;
    return;
bb_2_if_then: ;
    v2_cp = 65533;
bb_3_if_end: ;
    v6_size = 0ULL;
    if ((v2_cp) < ((uint32_t)(128))) goto bb_10_if_then; else goto bb_11_if_else;
bb_4_sc_rhs: ;
    __t1 = ((v2_cp) <= ((uint32_t)(57343)));
    goto bb_6_sc_merge;
bb_5_sc_short: ;
    __t1 = false;
bb_6_sc_merge: ;
    if (__t1) goto bb_8_sc_short;
    __t0 = ((v2_cp) > ((uint32_t)(1114111)));
    goto bb_9_sc_merge;
bb_8_sc_short: ;
    __t0 = true;
bb_9_sc_merge: ;
    if (__t0) goto bb_2_if_then; else goto bb_3_if_end;
bb_10_if_then: ;
    (v5_data)[0LL] = ((char)(v2_cp));
    v6_size = 1ULL;
    goto bb_12_if_end;
bb_11_if_else: ;
    if ((v2_cp) < ((uint32_t)(2048))) goto bb_13_if_then; else goto bb_14_if_else;
bb_12_if_end: ;
    ((((struct cxy_OutputStream_233 *)(this)))->__vptr)->append(((void *)(this)), ((void *)(v5_data)), v6_size);
    goto bb_1_exit;
bb_13_if_then: ;
    (v5_data)[0LL] = ((char)(((192) | ((((uint32_t)(v2_cp)) >> ((uint32_t)(6) & 31U))))));
    (v5_data)[1LL] = ((char)(((128) | (((v2_cp) & (63))))));
    v6_size = 2ULL;
    goto bb_15_if_end;
bb_14_if_else: ;
    if ((v2_cp) < ((uint32_t)(65536))) goto bb_16_if_then; else goto bb_17_if_else;
bb_15_if_end: ;
    goto bb_12_if_end;
bb_16_if_then: ;
    (v5_data)[0LL] = ((char)(((224) | ((((uint32_t)(v2_cp)) >> ((uint32_t)(12) & 31U))))));
    (v5_data)[1LL] = ((char)(((128) | ((((((uint32_t)(v2_cp)) >> ((uint32_t)(6) & 31U))) & (63))))));
    (v5_data)[2LL] = ((char)(((128) | (((v2_cp) & (63))))));
    v6_size = 3ULL;
    goto bb_18_if_end;
bb_17_if_else: ;
    (v5_data)[0LL] = ((char)(((240) | ((((uint32_t)(v2_cp)) >> ((uint32_t)(18) & 31U))))));
    (v5_data)[1LL] = ((char)(((128) | ((((((uint32_t)(v2_cp)) >> ((uint32_t)(12) & 31U))) & (63))))));
    (v5_data)[2LL] = ((char)(((128) | ((((((uint32_t)(v2_cp)) >> ((uint32_t)(6) & 31U))) & (63))))));
    (v5_data)[3LL] = ((char)(((128) | (((v2_cp) & (63))))));
    v6_size = 4ULL;
bb_18_if_end: ;
    goto bb_15_if_end;
}

struct __cxy_opt_u64 strview_indexOf_215(struct cxy_strview_178 * this, char ch) {
    struct __cxy_opt_u64 __ret = {0};
    uint64_t v3_i = 0;
    v3_i = 0ULL;
    goto bb_2_while_cond;
bb_1_exit: ;
    return __ret;
bb_2_while_cond: ;
    if ((v3_i) < ((this)->_size)) goto bb_3_while_body; else goto bb_4_while_end;
bb_3_while_body: ;
    if ((((this)->s)[v3_i]) == (ch)) goto bb_5_if_then; else goto bb_6_if_end;
bb_4_while_end: ;
    __ret = ((struct __cxy_opt_u64){0});
    goto bb_1_exit;
bb_5_if_then: ;
    __ret = ((struct __cxy_opt_u64){1, v3_i});
    goto bb_1_exit;
bb_6_if_end: ;
    ((v3_i)++);
    goto bb_2_while_cond;
}

char * __vt_thunk_IOError_what_2965_127(void * __p0) {
    return ((char *)(IOError_what_2965(__p0)));
}

void __defaults_init_cxy_FileDescriptor_2985(struct cxy_FileDescriptor_2985 * this) {
    (this)->fd = (-(1));
    (this)->closeAfter = false;
    return;
}

void __dtor_cxy_CoroutineScheduler_3108(void * obj) {
    struct cxy_CoroutineScheduler_3108 * self = nullptr;
    self = ((struct cxy_CoroutineScheduler_3108 *)(obj));
    CoroutineScheduler_op__deinit_3147(self);
    return;
}

static void __cxy_init_g_21(void) {
    g_UNSET_POS_3598 = 18446744073709551615ULL;
}

static void __cxy_init_g_29(void) {
    g_IFLAG_MULTILINE_3574 = 4ULL;
}

void Vector_push__p_char_2917(struct cxy_Vector_2907__p_char * this, char * item) {
    Vector_grow__p_char_2913(this);
    ((this)->_data)[(this)->_size] = item;
    (((this)->_size)++);
    return;
}

struct cxy_String_244 * Vector_op__idx__String_244_2925(struct cxy_Vector_2907__String_244 * this, int32_t index) {
    struct cxy_String_244 * __ret = nullptr;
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
    __ret = ((this)->_data)[index];
    goto bb_1_exit;
}

uint64_t Vector_size__String_244_2944(struct cxy_Vector_2907__String_244 * this) {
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

void Vector_clear__String_244_2915(struct cxy_Vector_2907__String_244 * this) {
    int64_t v1_i = 0;
    int64_t __t0 = 0;
    v1_i = ((int64_t)(0));
    __t0 = ((int64_t)((this)->_size));
    goto bb_2_for_cond;
bb_1_exit: ;
    return;
bb_2_for_cond: ;
    if ((v1_i) < (__t0)) goto bb_3_for_body; else goto bb_5_for_end;
bb_3_for_body: ;
    __smart_ptr_drop(((void *)(((this)->_data)[v1_i])));
    v1_i = ((v1_i) + (1LL));
    goto bb_2_for_cond;
bb_5_for_end: ;
    (this)->_size = 0ULL;
    goto bb_1_exit;
}

void Vector_clear__TraceEnvPair_1_2915(struct cxy_Vector_2907__TraceEnvPair_1 * this) {
    int64_t v1_i = 0;
    int64_t __t0 = 0;
    v1_i = ((int64_t)(0));
    __t0 = ((int64_t)((this)->_size));
    goto bb_2_for_cond;
bb_1_exit: ;
    return;
bb_2_for_cond: ;
    if ((v1_i) < (__t0)) goto bb_3_for_body; else goto bb_5_for_end;
bb_3_for_body: ;
    __dtor_cxy_TraceEnvPair_1((&(((this)->_data)[v1_i])));
    v1_i = ((v1_i) + (1LL));
    goto bb_2_for_cond;
bb_5_for_end: ;
    (this)->_size = 0ULL;
    goto bb_1_exit;
}

void Vector_op__deinit__u32_2916(struct cxy_Vector_2907__u32 * this) {
    Vector_clear__u32_2915(this);
    if (((this)->_data) != (nullptr)) goto bb_2_if_then; else goto bb_3_if_end;
bb_1_exit: ;
    return;
bb_2_if_then: ;
    __free_buffer(((void *)((this)->_data)));
    (this)->_data = nullptr;
bb_3_if_end: ;
    goto bb_1_exit;
}

void Vector_op__deinit__Span_3592_2916(struct cxy_Vector_2907__Span_3592 * this) {
    Vector_clear__Span_3592_2915(this);
    if (((this)->_data) != (nullptr)) goto bb_2_if_then; else goto bb_3_if_end;
bb_1_exit: ;
    return;
bb_2_if_then: ;
    __free_buffer(((void *)((this)->_data)));
    (this)->_data = nullptr;
bb_3_if_end: ;
    goto bb_1_exit;
}

struct cxy_strview_178 cast__strview_178_4129(struct __cxy_un_string_strview_178_String_244_Path_4102 * path) {
    struct cxy_strview_178 __ret = {0};
    struct __cxy_un_string_strview_178_String_244_Path_4102 * __t0 = nullptr;
    char * v3_s = nullptr;
    struct cxy_strview_178 __t1 = {0};
    struct cxy_strview_178 v5_s = {0};
    struct cxy_String_244 * v6_s = {0};
    struct cxy_strview_178 __t2 = {0};
    struct cxy_Path_4102 v8_p = {0};
    struct cxy_strview_178 __t3 = {0};
    __t0 = path;
    switch ((__t0)->tag) {
        case 1: goto bb_3_match_case;
        case 2: goto bb_4_match_case;
        case 3: goto bb_5_match_case;
        case 4: goto bb_6_match_case;
        default: goto bb_2_match_end;
    }
bb_1_exit: ;
    return __ret;
bb_2_match_end: ;
    goto bb_1_exit;
bb_3_match_case: ;
    v3_s = ((__t0)->val)._1;
    __t1 = ((struct cxy_strview_178){0});
    strview_op__init_182((&(__t1)), v3_s);
    __ret = __t1;
    goto bb_1_exit;
bb_4_match_case: ;
    v5_s = ((__t0)->val)._2;
    __ret = v5_s;
    goto bb_1_exit;
bb_5_match_case: ;
    v6_s = ((__t0)->val)._3;
    __t2 = String_s_303(v6_s);
    __ret = __t2;
    goto bb_1_exit;
bb_6_match_case: ;
    v8_p = ((__t0)->val)._4;
    __t3 = Path_s_4117((&(v8_p)));
    __ret = __t3;
    goto bb_1_exit;
}

void Vector_op__init__CharClass_3588_2914(struct cxy_Vector_2907__CharClass_3588 * this, uint64_t initialSize) {
    uint64_t v2_es = 0;
    bool __t0 = 0;
    void * __t1 = nullptr;
    (this)->_size = 0ULL;
    (this)->_capacity = initialSize;
    if (((this)->_capacity) > (0ULL)) goto bb_2_if_then; else goto bb_3_if_else;
bb_1_exit: ;
    return;
bb_2_if_then: ;
    v2_es = Vector_elemSize__CharClass_3588_2912(this);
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
    (this)->_data = ((struct cxy_CharClass_3588 *)(__t1));
    if ((v2_es) > (0ULL)) goto bb_8_if_then; else goto bb_9_if_end;
bb_8_if_then: ;
    __cxy_assert((((this)->_data) != (nullptr)), "stdlib/vector.cxy", 62ULL, 17ULL);
bb_9_if_end: ;
    goto bb_4_if_end;
}

void Vector_push__Inst_3582_2917(struct cxy_Vector_2907__Inst_3582 * this, struct cxy_Inst_3582 item) {
    Vector_grow__Inst_3582_2913(this);
    ((this)->_data)[(this)->_size] = item;
    (((this)->_size)++);
    return;
}

void Vector_push__CharClass_3588_2917(struct cxy_Vector_2907__CharClass_3588 * this, struct cxy_CharClass_3588 item) {
    Vector_grow__CharClass_3588_2913(this);
    ((this)->_data)[(this)->_size] = item;
    (((this)->_size)++);
    return;
}

bool Vector_empty__Inst_3582_2945(struct cxy_Vector_2907__Inst_3582 * this) {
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

void Vector_clear__OnePassFrame_3677_2915(struct cxy_Vector_2907__OnePassFrame_3677 * this) {
    (this)->_size = 0ULL;
    return;
}

void Vector_grow__Span_3592_2913(struct cxy_Vector_2907__Span_3592 * this) {
    uint64_t v1_newCap = 0;
    uint64_t __t0 = 0;
    uint64_t v3_es = 0;
    bool __t1 = 0;
    struct cxy_Span_3592 * v5_newData = nullptr;
    void * __t2 = nullptr;
    if (((this)->_size) >= ((this)->_capacity)) goto bb_2_if_then; else goto bb_3_if_end;
bb_1_exit: ;
    return;
bb_2_if_then: ;
    if (((this)->_capacity) < (2ULL)) goto bb_4_tern_then; else goto bb_5_tern_else;
bb_3_if_end: ;
    goto bb_1_exit;
bb_4_tern_then: ;
    __t0 = 4ULL;
    goto bb_6_tern_merge;
bb_5_tern_else: ;
    __t0 = (((this)->_capacity) + ((((this)->_capacity) / (2ULL))));
bb_6_tern_merge: ;
    v1_newCap = __t0;
    __cxy_assert(((v1_newCap) > ((this)->_capacity)), "stdlib/vector.cxy", 37ULL, 13ULL);
    v3_es = Vector_elemSize__Span_3592_2912(this);
    if ((v3_es) == (0ULL)) goto bb_8_sc_short;
    __t1 = ((v1_newCap) <= (__cxy_udiv64(((~(0ULL))), (v3_es), "stdlib/vector.cxy", 33ULL)));
    goto bb_9_sc_merge;
bb_8_sc_short: ;
    __t1 = true;
bb_9_sc_merge: ;
    __cxy_assert(__t1, "stdlib/vector.cxy", 39ULL, 13ULL);
    __t2 = __realloc_buffer(((void *)((this)->_data)), ((v3_es) * (v1_newCap)));
    v5_newData = ((struct cxy_Span_3592 *)(__t2));
    if ((v3_es) > (0ULL)) goto bb_10_if_then; else goto bb_11_if_end;
bb_10_if_then: ;
    __cxy_assert(((v5_newData) != (nullptr)), "stdlib/vector.cxy", 42ULL, 17ULL);
bb_11_if_end: ;
    (this)->_data = v5_newData;
    (this)->_capacity = v1_newCap;
    goto bb_3_if_end;
}

struct cxy_Path_4102 cast__Path_4102_4129(struct __cxy_un_string_strview_178_String_244_Path_4102 * path) {
    struct cxy_Path_4102 __ret = {0};
    struct __cxy_un_string_strview_178_String_244_Path_4102 * __t0 = nullptr;
    char * v3_s = nullptr;
    struct cxy_Path_4102 __t1 = {0};
    struct cxy_strview_178 v5_s = {0};
    struct cxy_Path_4102 __t2 = {0};
    struct cxy_String_244 * v7_s = {0};
    struct cxy_Path_4102 __t3 = {0};
    struct cxy_Path_4102 v9_p = {0};
    __t0 = path;
    switch ((__t0)->tag) {
        case 1: goto bb_3_match_case;
        case 2: goto bb_4_match_case;
        case 3: goto bb_5_match_case;
        case 4: goto bb_6_match_case;
        default: goto bb_2_match_end;
    }
bb_1_exit: ;
    return __ret;
bb_2_match_end: ;
    goto bb_1_exit;
bb_3_match_case: ;
    v3_s = ((__t0)->val)._1;
    __t1 = ((struct cxy_Path_4102){0});
    __defaults_init_cxy_Path_4102((&(__t1)));
    Path_op__init_4105((&(__t1)), v3_s);
    __ret = __t1;
    memset(&__t1, 0, sizeof(__t1));
    goto bb_1_exit;
bb_4_match_case: ;
    v5_s = ((__t0)->val)._2;
    __t2 = ((struct cxy_Path_4102){0});
    __defaults_init_cxy_Path_4102((&(__t2)));
    Path_op__init_4107((&(__t2)), v5_s);
    __ret = __t2;
    memset(&__t2, 0, sizeof(__t2));
    goto bb_1_exit;
bb_5_match_case: ;
    v7_s = ((__t0)->val)._3;
    __t3 = ((struct cxy_Path_4102){0});
    __defaults_init_cxy_Path_4102((&(__t3)));
    Path_op__init_4106((&(__t3)), ((struct cxy_String_244 *)__smart_ptr_get((sptr)(v7_s))));
    __ret = __t3;
    memset(&__t3, 0, sizeof(__t3));
    goto bb_1_exit;
bb_6_match_case: ;
    v9_p = ((__t0)->val)._4;
    __ret = __copy_cxy_Path_4102(&(v9_p));
    goto bb_1_exit;
}

void Vector_grow__i32_2913(struct cxy_Vector_2907__i32 * this) {
    uint64_t v1_newCap = 0;
    uint64_t __t0 = 0;
    uint64_t v3_es = 0;
    bool __t1 = 0;
    int32_t * v5_newData = nullptr;
    void * __t2 = nullptr;
    if (((this)->_size) >= ((this)->_capacity)) goto bb_2_if_then; else goto bb_3_if_end;
bb_1_exit: ;
    return;
bb_2_if_then: ;
    if (((this)->_capacity) < (2ULL)) goto bb_4_tern_then; else goto bb_5_tern_else;
bb_3_if_end: ;
    goto bb_1_exit;
bb_4_tern_then: ;
    __t0 = 4ULL;
    goto bb_6_tern_merge;
bb_5_tern_else: ;
    __t0 = (((this)->_capacity) + ((((this)->_capacity) / (2ULL))));
bb_6_tern_merge: ;
    v1_newCap = __t0;
    __cxy_assert(((v1_newCap) > ((this)->_capacity)), "stdlib/vector.cxy", 37ULL, 13ULL);
    v3_es = Vector_elemSize__i32_2912(this);
    if ((v3_es) == (0ULL)) goto bb_8_sc_short;
    __t1 = ((v1_newCap) <= (__cxy_udiv64(((~(0ULL))), (v3_es), "stdlib/vector.cxy", 33ULL)));
    goto bb_9_sc_merge;
bb_8_sc_short: ;
    __t1 = true;
bb_9_sc_merge: ;
    __cxy_assert(__t1, "stdlib/vector.cxy", 39ULL, 13ULL);
    __t2 = __realloc_buffer(((void *)((this)->_data)), ((v3_es) * (v1_newCap)));
    v5_newData = ((int32_t *)(__t2));
    if ((v3_es) > (0ULL)) goto bb_10_if_then; else goto bb_11_if_end;
bb_10_if_then: ;
    __cxy_assert(((v5_newData) != (nullptr)), "stdlib/vector.cxy", 42ULL, 17ULL);
bb_11_if_end: ;
    (this)->_data = v5_newData;
    (this)->_capacity = v1_newCap;
    goto bb_3_if_end;
}

uint64_t Vector_elemSize__OnePassFrame_3677_2912(struct cxy_Vector_2907__OnePassFrame_3677 * this) {
    uint64_t __ret = 0;
    __ret = sizeof(struct cxy_OnePassFrame_3677);
    return __ret;
}

struct cxy_ClosureFrame_3626 Vector_pop__ClosureFrame_3626_2919(struct cxy_Vector_2907__ClosureFrame_3626 * this) {
    struct cxy_ClosureFrame_3626 __ret = {0};
    struct cxy_ClosureFrame_3626 v2_item = {0};
    __cxy_assert((((this)->_size) > (0ULL)), "stdlib/vector.cxy", 105ULL, 9ULL);
    (((this)->_size)--);
    v2_item = ((this)->_data)[(this)->_size];
    __ret = v2_item;
    return __ret;
}

void Vector_grow__ClosureFrame_3626_2913(struct cxy_Vector_2907__ClosureFrame_3626 * this) {
    uint64_t v1_newCap = 0;
    uint64_t __t0 = 0;
    uint64_t v3_es = 0;
    bool __t1 = 0;
    struct cxy_ClosureFrame_3626 * v5_newData = nullptr;
    void * __t2 = nullptr;
    if (((this)->_size) >= ((this)->_capacity)) goto bb_2_if_then; else goto bb_3_if_end;
bb_1_exit: ;
    return;
bb_2_if_then: ;
    if (((this)->_capacity) < (2ULL)) goto bb_4_tern_then; else goto bb_5_tern_else;
bb_3_if_end: ;
    goto bb_1_exit;
bb_4_tern_then: ;
    __t0 = 4ULL;
    goto bb_6_tern_merge;
bb_5_tern_else: ;
    __t0 = (((this)->_capacity) + ((((this)->_capacity) / (2ULL))));
bb_6_tern_merge: ;
    v1_newCap = __t0;
    __cxy_assert(((v1_newCap) > ((this)->_capacity)), "stdlib/vector.cxy", 37ULL, 13ULL);
    v3_es = Vector_elemSize__ClosureFrame_3626_2912(this);
    if ((v3_es) == (0ULL)) goto bb_8_sc_short;
    __t1 = ((v1_newCap) <= (__cxy_udiv64(((~(0ULL))), (v3_es), "stdlib/vector.cxy", 33ULL)));
    goto bb_9_sc_merge;
bb_8_sc_short: ;
    __t1 = true;
bb_9_sc_merge: ;
    __cxy_assert(__t1, "stdlib/vector.cxy", 39ULL, 13ULL);
    __t2 = __realloc_buffer(((void *)((this)->_data)), ((v3_es) * (v1_newCap)));
    v5_newData = ((struct cxy_ClosureFrame_3626 *)(__t2));
    if ((v3_es) > (0ULL)) goto bb_10_if_then; else goto bb_11_if_end;
bb_10_if_then: ;
    __cxy_assert(((v5_newData) != (nullptr)), "stdlib/vector.cxy", 42ULL, 17ULL);
bb_11_if_end: ;
    (this)->_data = v5_newData;
    (this)->_capacity = v1_newCap;
    goto bb_3_if_end;
}

#if defined(__clang__)
#pragma clang diagnostic pop
#elif defined(__GNUC__)
#pragma GCC diagnostic pop
#else
#error "Unsupported compiler"
#endif

