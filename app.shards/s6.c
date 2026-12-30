#include "common.h"
static struct __cxy_opt_u64 String_append_260(struct cxy_String_244 * this, char * str, uint64_t size);

static struct __cxy_opt_u64 String_append_260(struct cxy_String_244 * this, char * str, uint64_t size) {
    struct __cxy_opt_u64 __ret = {0};
    char * v4_p = nullptr;
    if (size) goto bb_2_if_then; else goto bb_3_if_end;
bb_1_exit: ;
    return __ret;
bb_2_if_then: ;
    String_grow_248(this, size);
    v4_p = (((this)->_data) + ((this)->_size));
    memmove(v4_p, str, size);
    (this)->_size = (((this)->_size) + (size));
    ((this)->_data)[(this)->_size] = ((char)(0));
bb_3_if_end: ;
    __ret = ((struct __cxy_opt_u64){1, size});
    goto bb_1_exit;
}

struct __cxy_opt_u64 __vt_thunk_String_append_260_27(void * __p0, void * __p1, uint64_t __p2) {
    return ((struct __cxy_opt_u64)(String_append_260(__p0, __p1, __p2)));
}

void __dtor_cxy_Vector_2907__String_244(void * obj) {
    struct cxy_Vector_2907__String_244 * self = nullptr;
    self = ((struct cxy_Vector_2907__String_244 *)(obj));
    Vector_op__deinit__String_244_2916(self);
    return;
}

struct cxy_strview_178 strview_substr_208(struct cxy_strview_178 * this, uint64_t start, int64_t count) {
    struct cxy_strview_178 __ret = {0};
    bool __t0 = 0;
    char * v5_q = nullptr;
    struct cxy_strview_178 __t1 = {0};
    __cxy_check(((start) <= ((this)->_size)), "__builtins.cxy", 841ULL, 9ULL);
    if ((count) == ((-(1LL)))) goto bb_2_if_then; else goto bb_3_if_else;
bb_1_exit: ;
    return __ret;
bb_2_if_then: ;
    count = ((int64_t)((((this)->_size) - (start))));
    goto bb_4_if_end;
bb_3_if_else: ;
    if ((count) >= (0LL)) goto bb_5_sc_rhs; else goto bb_6_sc_short;
bb_4_if_end: ;
    v5_q = ((char *)((this)->s));
    __t1 = ((struct cxy_strview_178){0});
    strview_op__init_183((&(__t1)), ((char *)(((v5_q) + (start)))), count);
    __ret = __t1;
    goto bb_1_exit;
bb_5_sc_rhs: ;
    __t0 = ((((uint64_t)(count))) <= ((((this)->_size) - (start))));
    goto bb_7_sc_merge;
bb_6_sc_short: ;
    __t0 = false;
bb_7_sc_merge: ;
    __cxy_check(__t0, "__builtins.cxy", 845ULL, 13ULL);
    goto bb_4_if_end;
}

char * String_op__str_301(struct cxy_String_244 * this) {
    char * __ret = nullptr;
    __ret = ((char *)((this)->_data));
    return __ret;
}

struct cxy_strview_178 String_view_304(struct cxy_String_244 * this) {
    struct cxy_strview_178 __ret = {0};
    bool __t0 = 0;
    struct cxy_strview_178 __t1 = {0};
    if ((this) == (nullptr)) goto bb_5_sc_short; else goto bb_4_sc_rhs;
bb_1_exit: ;
    return __ret;
bb_2_if_then: ;
    __ret = ((struct cxy_strview_178){"", 0ULL});
    goto bb_1_exit;
bb_3_if_end: ;
    __t1 = ((struct cxy_strview_178){0});
    strview_op__init_183((&(__t1)), ((char *)((this)->_data)), (this)->_size);
    __ret = __t1;
    goto bb_1_exit;
bb_4_sc_rhs: ;
    __t0 = (((this)->_size) == (0ULL));
    goto bb_6_sc_merge;
bb_5_sc_short: ;
    __t0 = true;
bb_6_sc_merge: ;
    if (__t0) goto bb_2_if_then; else goto bb_3_if_end;
}

void __dtor_cxy_Vector_2907__TraceEnvPair_1(void * obj) {
    struct cxy_Vector_2907__TraceEnvPair_1 * self = nullptr;
    self = ((struct cxy_Vector_2907__TraceEnvPair_1 *)(obj));
    Vector_op__deinit__TraceEnvPair_1_2916(self);
    return;
}

struct cxy_OutputStream_233 * OutputStream_op__lshift__String_244_243(struct cxy_OutputStream_233 * this, struct cxy_String_244 * val) {
    struct cxy_OutputStream_233 * __ret = nullptr;
    bool __t0 = 0;
    uint64_t __t1 = 0;
    __t0 = isnull__String_244_232(val);
    if (__t0) goto bb_2_if_then; else goto bb_3_if_else;
bb_1_exit: ;
    return __ret;
bb_2_if_then: ;
    OutputStream_appendString_235(this, "null");
    goto bb_4_if_end;
bb_3_if_else: ;
    __t1 = String_size_297(((struct cxy_String_244 *)(val)));
    ((((struct cxy_OutputStream_233 *)(this)))->__vptr)->append(((void *)(this)), ((void *)((val)->_data)), __t1);
bb_4_if_end: ;
    __ret = this;
    goto bb_1_exit;
}

void __dtor___cxy_un_string_strview_178_String_244(struct __cxy_un_string_strview_178_String_244 * self) {
    switch ((self)->tag) {
        case 3: goto bb_2_ud;
        default: goto bb_1_exit;
    }
bb_1_exit: ;
    return;
bb_2_ud: ;
    __smart_ptr_drop(((void *)(((self)->val)._3)));
    (self)->tag = 0;
    goto bb_1_exit;
}

struct __cxy_un_string_strview_178_String_244 __copy___cxy_un_string_strview_178_String_244(struct __cxy_un_string_strview_178_String_244 * src) {
    struct __cxy_un_string_strview_178_String_244 res = {0};
    res = (*(src));
    switch ((src)->tag) {
        case 2: goto bb_2_uc;
        case 3: goto bb_3_uc;
        default: goto bb_1_exit;
    }
bb_1_exit: ;
    return res;
bb_2_uc: ;
    ((res).val)._2 = strview_op__copy_202((&(((src)->val)._2)));
    goto bb_1_exit;
bb_3_uc: ;
    ((res).val)._3 = ((struct cxy_String_244 *)__smart_ptr_get((sptr)(((src)->val)._3)));
    goto bb_1_exit;
}

void Exception_op__deinit_143(struct cxy_Exception_137 * this) {
    if (((this)->stackTrace) != (nullptr)) goto bb_2_if_then; else goto bb_3_if_end;
bb_1_exit: ;
    return;
bb_2_if_then: ;
    __cxy_stack_trace_destroy((this)->stackTrace);
    (this)->stackTrace = nullptr;
bb_3_if_end: ;
    goto bb_1_exit;
}

void __dtor___cxy_cl_fn_p_void_p_void__void(struct __cxy_cl_fn_p_void_p_void__void * self) {
    if (((self)->dtor) != (nullptr)) goto bb_1_if_then; else goto bb_2_exit;
bb_1_if_then: ;
    (self)->dtor((self)->env);
    (self)->env = nullptr;
    (self)->dtor = nullptr;
bb_2_exit: ;
    return;
}

struct __cxy_cl_fn_p_void_p_void__void __copy___cxy_cl_fn_p_void_p_void__void(struct __cxy_cl_fn_p_void_p_void__void * src) {
    if (((src)->dtor) != (nullptr)) goto bb_1_if_then; else goto bb_3_exit;
bb_1_if_then: ;
    if (((src)->env) != (nullptr)) goto bb_2_if_then; else goto bb_3_exit;
bb_2_if_then: ;
    __smart_ptr_get((src)->env);
bb_3_exit: ;
    return (*(src));
}

void __dtor___cxy_cl_fn_p_void_u64_p_char__void(struct __cxy_cl_fn_p_void_u64_p_char__void * self) {
    if (((self)->dtor) != (nullptr)) goto bb_1_if_then; else goto bb_2_exit;
bb_1_if_then: ;
    (self)->dtor((self)->env);
    (self)->env = nullptr;
    (self)->dtor = nullptr;
bb_2_exit: ;
    return;
}

struct __cxy_cl_fn_p_void_u64_p_char__void __copy___cxy_cl_fn_p_void_u64_p_char__void(struct __cxy_cl_fn_p_void_u64_p_char__void * src) {
    if (((src)->dtor) != (nullptr)) goto bb_1_if_then; else goto bb_3_exit;
bb_1_if_then: ;
    if (((src)->env) != (nullptr)) goto bb_2_if_then; else goto bb_3_exit;
bb_2_if_then: ;
    __smart_ptr_get((src)->env);
bb_3_exit: ;
    return (*(src));
}

struct cxy_OutputStream_233 * OutputStream_op__lshift__un_string_strview_178_String_244_243(struct cxy_OutputStream_233 * this, struct __cxy_un_string_strview_178_String_244 * val) {
    struct cxy_OutputStream_233 * __ret = nullptr;
    struct __cxy_un_string_strview_178_String_244 * __t0 = nullptr;
    char * v4_y = nullptr;
    struct cxy_strview_178 v5_y = {0};
    struct cxy_String_244 * v6_y = {0};
    __t0 = val;
    switch ((__t0)->tag) {
        case 1: goto bb_3_match_case;
        case 2: goto bb_4_match_case;
        case 3: goto bb_5_match_case;
        default: goto bb_2_match_end;
    }
bb_1_exit: ;
    return __ret;
bb_2_match_end: ;
    __ret = this;
    goto bb_1_exit;
bb_3_match_case: ;
    v4_y = ((__t0)->val)._1;
    OutputStream_op__lshift__string_243(this, (&(v4_y)));
    goto bb_2_match_end;
bb_4_match_case: ;
    v5_y = ((__t0)->val)._2;
    OutputStream_op__lshift__strview_178_243(this, (&(v5_y)));
    goto bb_2_match_end;
bb_5_match_case: ;
    v6_y = ((__t0)->val)._3;
    OutputStream_op__lshift__String_244_243(this, v6_y);
    goto bb_2_match_end;
}

char * String_reserve_257(struct cxy_String_244 * this, uint64_t size) {
    char * __ret = nullptr;
    char * __t0 = nullptr;
    String_grow_248(this, size);
    __t0 = String_tail_256(this);
    __ret = __t0;
    return __ret;
}

void __dtor_cxy_Vector_2907__OnePassFrame_3677(void * obj) {
    struct cxy_Vector_2907__OnePassFrame_3677 * self = nullptr;
    self = ((struct cxy_Vector_2907__OnePassFrame_3677 *)(obj));
    Vector_op__deinit__OnePassFrame_3677_2916(self);
    return;
}

void __dtor___cxy_res_strview_178(struct __cxy_res_strview_178 * self) {
    if (((self)->tag) == (1)) goto bb_2_if_then; else goto bb_3_exit;
bb_2_if_then: ;
    __smart_ptr_drop(((self)->val)._1);
    (self)->tag = 2;
bb_3_exit: ;
    return;
}

struct __cxy_opt_u64 _strviewTwoWay_174(uint8_t * hay, uint64_t n, uint8_t * pat, uint64_t m, bool reverse, bool ignoreCase) {
    struct __cxy_opt_u64 __ret = {0};
    struct __cxy_tup_u64_u64 v7_r1 = {0};
    struct __cxy_tup_u64_u64 v8_r2 = {0};
    uint64_t v9_ell = 0;
    uint64_t v10_per = 0;
    bool v11_periodic = 0;
    uint64_t v12_idx = 0;
    uint8_t __t0 = 0;
    uint8_t __t1 = 0;
    uint64_t v15_limit = 0;
    uint64_t v16_pos = 0;
    uint64_t v17_mem = 0;
    uint64_t v18_i = 0;
    uint64_t __t2 = 0;
    bool __t3 = 0;
    uint64_t v23_j = 0;
    bool __t6 = 0;
    uint64_t __t9 = 0;
    uint64_t v28_rightLen = 0;
    uint64_t __t10 = 0;
    uint64_t v30_pos = 0;
    uint64_t v31_i = 0;
    bool __t11 = 0;
    uint64_t v35_j = 0;
    bool __t14 = 0;
    uint64_t __t17 = 0;
    v7_r1 = _strviewMaxSuffix_173(pat, m, false, reverse, ignoreCase);
    v8_r2 = _strviewMaxSuffix_173(pat, m, true, reverse, ignoreCase);
    v9_ell = (v7_r1)._0;
    v10_per = (v7_r1)._1;
    if (((v8_r2)._0) > (v9_ell)) goto bb_2_if_then; else goto bb_3_if_end;
bb_1_exit: ;
    return __ret;
bb_2_if_then: ;
    v9_ell = (v8_r2)._0;
    v10_per = (v8_r2)._1;
bb_3_if_end: ;
    v11_periodic = ((((v9_ell) * (2ULL))) < (m));
    if (v11_periodic) goto bb_4_if_then; else goto bb_5_if_end;
bb_4_if_then: ;
    v12_idx = 0ULL;
    goto bb_6_while_cond;
bb_5_if_end: ;
    v15_limit = ((n) - (m));
    if (v11_periodic) goto bb_11_if_then; else goto bb_12_if_else;
bb_6_while_cond: ;
    if ((v12_idx) < (v9_ell)) goto bb_7_while_body; else goto bb_8_while_end;
bb_7_while_body: ;
    __t0 = _strviewByte_172(pat, m, v12_idx, reverse, ignoreCase);
    __t1 = _strviewByte_172(pat, m, ((v10_per) + (v12_idx)), reverse, ignoreCase);
    if ((__t0) != (__t1)) goto bb_9_if_then; else goto bb_10_if_end;
bb_8_while_end: ;
    goto bb_5_if_end;
bb_9_if_then: ;
    v11_periodic = false;
    goto bb_8_while_end;
bb_10_if_end: ;
    ((v12_idx)++);
    goto bb_6_while_cond;
bb_11_if_then: ;
    v16_pos = 0ULL;
    v17_mem = 0ULL;
    goto bb_14_while_cond;
bb_12_if_else: ;
    v28_rightLen = ((m) - (v9_ell));
    if ((v9_ell) > (v28_rightLen)) goto bb_40_tern_then; else goto bb_41_tern_else;
    goto bb_1_exit;
bb_14_while_cond: ;
    if ((v16_pos) <= (v15_limit)) goto bb_15_while_body; else goto bb_16_while_end;
bb_15_while_body: ;
    if ((v9_ell) > (v17_mem)) goto bb_17_tern_then; else goto bb_18_tern_else;
bb_16_while_end: ;
    __ret = ((struct __cxy_opt_u64){0});
    goto bb_1_exit;
bb_17_tern_then: ;
    __t2 = v9_ell;
    goto bb_19_tern_merge;
bb_18_tern_else: ;
    __t2 = v17_mem;
bb_19_tern_merge: ;
    v18_i = __t2;
bb_20_while_cond: ;
    if ((v18_i) < (m)) goto bb_23_sc_rhs; else goto bb_24_sc_short;
bb_21_while_body: ;
    ((v18_i)++);
    goto bb_20_while_cond;
bb_22_while_end: ;
    if ((v18_i) < (m)) goto bb_26_if_then; else goto bb_27_if_else;
bb_23_sc_rhs: ;
    __t0 = _strviewByte_172(pat, m, v18_i, reverse, ignoreCase);
    __t1 = _strviewByte_172(hay, n, ((v16_pos) + (v18_i)), reverse, ignoreCase);
    __t3 = ((__t0) == (__t1));
    goto bb_25_sc_merge;
bb_24_sc_short: ;
    __t3 = false;
bb_25_sc_merge: ;
    if (__t3) goto bb_21_while_body; else goto bb_22_while_end;
bb_26_if_then: ;
    v16_pos = ((v16_pos) + (((((v18_i) - (v9_ell))) + (1ULL))));
    v17_mem = 0ULL;
    goto bb_28_if_end;
bb_27_if_else: ;
    v23_j = v9_ell;
    goto bb_29_while_cond;
bb_28_if_end: ;
    goto bb_14_while_cond;
bb_29_while_cond: ;
    if ((v23_j) > (v17_mem)) goto bb_32_sc_rhs; else goto bb_33_sc_short;
bb_30_while_body: ;
    ((v23_j)--);
    goto bb_29_while_cond;
bb_31_while_end: ;
    if ((v23_j) <= (v17_mem)) goto bb_35_if_then; else goto bb_36_if_end;
bb_32_sc_rhs: ;
    __t0 = _strviewByte_172(pat, m, ((v23_j) - (1ULL)), reverse, ignoreCase);
    __t1 = _strviewByte_172(hay, n, ((((v16_pos) + (v23_j))) - (1ULL)), reverse, ignoreCase);
    __t6 = ((__t0) == (__t1));
    goto bb_34_sc_merge;
bb_33_sc_short: ;
    __t6 = false;
bb_34_sc_merge: ;
    if (__t6) goto bb_30_while_body; else goto bb_31_while_end;
bb_35_if_then: ;
    if (reverse) goto bb_37_tern_then; else goto bb_38_tern_else;
bb_36_if_end: ;
    v16_pos = ((v16_pos) + (v10_per));
    v17_mem = ((m) - (v10_per));
    goto bb_28_if_end;
bb_37_tern_then: ;
    __t9 = ((((n) - (v16_pos))) - (m));
    goto bb_39_tern_merge;
bb_38_tern_else: ;
    __t9 = v16_pos;
bb_39_tern_merge: ;
    __ret = ((struct __cxy_opt_u64){1, __t9});
    goto bb_1_exit;
bb_40_tern_then: ;
    __t10 = v9_ell;
    goto bb_42_tern_merge;
bb_41_tern_else: ;
    __t10 = v28_rightLen;
bb_42_tern_merge: ;
    v10_per = ((__t10) + (1ULL));
    v30_pos = 0ULL;
bb_43_while_cond: ;
    if ((v30_pos) <= (v15_limit)) goto bb_44_while_body; else goto bb_45_while_end;
bb_44_while_body: ;
    v31_i = v9_ell;
    goto bb_46_while_cond;
bb_45_while_end: ;
    __ret = ((struct __cxy_opt_u64){0});
    goto bb_1_exit;
bb_46_while_cond: ;
    if ((v31_i) < (m)) goto bb_49_sc_rhs; else goto bb_50_sc_short;
bb_47_while_body: ;
    ((v31_i)++);
    goto bb_46_while_cond;
bb_48_while_end: ;
    if ((v31_i) < (m)) goto bb_52_if_then; else goto bb_53_if_else;
bb_49_sc_rhs: ;
    __t0 = _strviewByte_172(pat, m, v31_i, reverse, ignoreCase);
    __t1 = _strviewByte_172(hay, n, ((v30_pos) + (v31_i)), reverse, ignoreCase);
    __t11 = ((__t0) == (__t1));
    goto bb_51_sc_merge;
bb_50_sc_short: ;
    __t11 = false;
bb_51_sc_merge: ;
    if (__t11) goto bb_47_while_body; else goto bb_48_while_end;
bb_52_if_then: ;
    v30_pos = ((v30_pos) + (((((v31_i) - (v9_ell))) + (1ULL))));
    goto bb_54_if_end;
bb_53_if_else: ;
    v35_j = v9_ell;
    goto bb_55_while_cond;
bb_54_if_end: ;
    goto bb_43_while_cond;
bb_55_while_cond: ;
    if ((v35_j) > (0ULL)) goto bb_58_sc_rhs; else goto bb_59_sc_short;
bb_56_while_body: ;
    ((v35_j)--);
    goto bb_55_while_cond;
bb_57_while_end: ;
    if ((v35_j) == (0ULL)) goto bb_61_if_then; else goto bb_62_if_end;
bb_58_sc_rhs: ;
    __t0 = _strviewByte_172(pat, m, ((v35_j) - (1ULL)), reverse, ignoreCase);
    __t1 = _strviewByte_172(hay, n, ((((v30_pos) + (v35_j))) - (1ULL)), reverse, ignoreCase);
    __t14 = ((__t0) == (__t1));
    goto bb_60_sc_merge;
bb_59_sc_short: ;
    __t14 = false;
bb_60_sc_merge: ;
    if (__t14) goto bb_56_while_body; else goto bb_57_while_end;
bb_61_if_then: ;
    if (reverse) goto bb_63_tern_then; else goto bb_64_tern_else;
bb_62_if_end: ;
    v30_pos = ((v30_pos) + (v10_per));
    goto bb_54_if_end;
bb_63_tern_then: ;
    __t17 = ((((n) - (v30_pos))) - (m));
    goto bb_65_tern_merge;
bb_64_tern_else: ;
    __t17 = v30_pos;
bb_65_tern_merge: ;
    __ret = ((struct __cxy_opt_u64){1, __t17});
    goto bb_1_exit;
}

void __defaults_init_cxy_CoroutineScheduler_3108(struct cxy_CoroutineScheduler_3108 * this) {
    struct cxy_Coroutine_3076 __t0 = {0};
    (this)->id = 0;
    (this)->running = nullptr;
    (this)->ready = ((struct cxy_List_3253__Coroutine_3076){0});
    __t0 = ((struct cxy_Coroutine_3076){0});
    __defaults_init_cxy_Coroutine_3076((&(__t0)));
    Coroutine_op__init_3094((&(__t0)), nullptr, 0);
    (this)->main = __t0;
    (this)->stacks = ((struct cxy_List_3253__CachedStack_3102){0});
    (this)->pendingFreeStack = nullptr;
    (this)->spawnPrev = nullptr;
    (this)->idGenerator = 1;
    (this)->counter = 0;
    (this)->eventLoop = nullptr;
    return;
}

char * * Vector_data__p_char_2946(struct cxy_Vector_2907__p_char * this) {
    char * * __ret = nullptr;
    char * * __t0 = nullptr;
    if ((((void *)(this))) != (nullptr)) goto bb_2_tern_then; else goto bb_3_tern_else;
bb_1_exit: ;
    return __ret;
bb_2_tern_then: ;
    __t0 = (this)->_data;
    goto bb_4_tern_merge;
bb_3_tern_else: ;
    __t0 = nullptr;
bb_4_tern_merge: ;
    __ret = __t0;
    goto bb_1_exit;
}

uint64_t Vector_elemSize__String_244_2912(struct cxy_Vector_2907__String_244 * this) {
    uint64_t __ret = 0;
    __ret = sizeof(void *);
    return __ret;
}

void Vector_grow__String_244_2913(struct cxy_Vector_2907__String_244 * this) {
    uint64_t v1_newCap = 0;
    uint64_t __t0 = 0;
    uint64_t v3_es = 0;
    bool __t1 = 0;
    struct cxy_String_244 * * v5_newData = nullptr;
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
    v3_es = Vector_elemSize__String_244_2912(this);
    if ((v3_es) == (0ULL)) goto bb_8_sc_short;
    __t1 = ((v1_newCap) <= (__cxy_udiv64(((~(0ULL))), (v3_es), "stdlib/vector.cxy", 33ULL)));
    goto bb_9_sc_merge;
bb_8_sc_short: ;
    __t1 = true;
bb_9_sc_merge: ;
    __cxy_assert(__t1, "stdlib/vector.cxy", 39ULL, 13ULL);
    __t2 = __realloc_buffer(((void *)((this)->_data)), ((v3_es) * (v1_newCap)));
    v5_newData = ((struct cxy_String_244 * *)(__t2));
    if ((v3_es) > (0ULL)) goto bb_10_if_then; else goto bb_11_if_end;
bb_10_if_then: ;
    __cxy_assert(((v5_newData) != (nullptr)), "stdlib/vector.cxy", 42ULL, 17ULL);
bb_11_if_end: ;
    (this)->_data = v5_newData;
    (this)->_capacity = v1_newCap;
    memset((((this)->_data) + ((this)->_size)), 0, ((v3_es) * ((((this)->_capacity) - ((this)->_size)))));
    goto bb_3_if_end;
}

struct cxy_Span_3592 * Vector_op__idx__Span_3592_2923(struct cxy_Vector_2907__Span_3592 * this, int32_t index) {
    struct cxy_Span_3592 * __ret = nullptr;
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

uint64_t Vector_elemSize__TraceEnvPair_1_2912(struct cxy_Vector_2907__TraceEnvPair_1 * this) {
    uint64_t __ret = 0;
    __ret = sizeof(struct cxy_TraceEnvPair_1);
    return __ret;
}

void Vector_grow__TraceEnvPair_1_2913(struct cxy_Vector_2907__TraceEnvPair_1 * this) {
    uint64_t v1_newCap = 0;
    uint64_t __t0 = 0;
    uint64_t v3_es = 0;
    bool __t1 = 0;
    struct cxy_TraceEnvPair_1 * v5_newData = nullptr;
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
    v3_es = Vector_elemSize__TraceEnvPair_1_2912(this);
    if ((v3_es) == (0ULL)) goto bb_8_sc_short;
    __t1 = ((v1_newCap) <= (__cxy_udiv64(((~(0ULL))), (v3_es), "stdlib/vector.cxy", 33ULL)));
    goto bb_9_sc_merge;
bb_8_sc_short: ;
    __t1 = true;
bb_9_sc_merge: ;
    __cxy_assert(__t1, "stdlib/vector.cxy", 39ULL, 13ULL);
    __t2 = __realloc_buffer(((void *)((this)->_data)), ((v3_es) * (v1_newCap)));
    v5_newData = ((struct cxy_TraceEnvPair_1 *)(__t2));
    if ((v3_es) > (0ULL)) goto bb_10_if_then; else goto bb_11_if_end;
bb_10_if_then: ;
    __cxy_assert(((v5_newData) != (nullptr)), "stdlib/vector.cxy", 42ULL, 17ULL);
bb_11_if_end: ;
    (this)->_data = v5_newData;
    (this)->_capacity = v1_newCap;
    memset((((this)->_data) + ((this)->_size)), 0, ((v3_es) * ((((this)->_capacity) - ((this)->_size)))));
    goto bb_3_if_end;
}

bool Vector_empty__strview_178_2945(struct cxy_Vector_2907__strview_178 * this) {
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

void Vector_op__init__Inst_3582_2914(struct cxy_Vector_2907__Inst_3582 * this, uint64_t initialSize) {
    uint64_t v2_es = 0;
    bool __t0 = 0;
    void * __t1 = nullptr;
    (this)->_size = 0ULL;
    (this)->_capacity = initialSize;
    if (((this)->_capacity) > (0ULL)) goto bb_2_if_then; else goto bb_3_if_else;
bb_1_exit: ;
    return;
bb_2_if_then: ;
    v2_es = Vector_elemSize__Inst_3582_2912(this);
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
    (this)->_data = ((struct cxy_Inst_3582 *)(__t1));
    if ((v2_es) > (0ULL)) goto bb_8_if_then; else goto bb_9_if_end;
bb_8_if_then: ;
    __cxy_assert((((this)->_data) != (nullptr)), "stdlib/vector.cxy", 62ULL, 17ULL);
bb_9_if_end: ;
    goto bb_4_if_end;
}

void Vector_clear__i32_2915(struct cxy_Vector_2907__i32 * this) {
    (this)->_size = 0ULL;
    return;
}

void Vector_clear__ClosureFrame_3626_2915(struct cxy_Vector_2907__ClosureFrame_3626 * this) {
    (this)->_size = 0ULL;
    return;
}

void Vector_clear__Span_3592_2915(struct cxy_Vector_2907__Span_3592 * this) {
    (this)->_size = 0ULL;
    return;
}

uint64_t Vector_size__Span_3592_2944(struct cxy_Vector_2907__Span_3592 * this) {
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

bool Vector_op__idx__bool_2923(struct cxy_Vector_2907__bool * this, int32_t index) {
    bool __ret = 0;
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
    __ret = ((this)->_data)[index];
    goto bb_1_exit;
}

void Vector_op__deinit__OnePassFrame_3677_2916(struct cxy_Vector_2907__OnePassFrame_3677 * this) {
    Vector_clear__OnePassFrame_3677_2915(this);
    if (((this)->_data) != (nullptr)) goto bb_2_if_then; else goto bb_3_if_end;
bb_1_exit: ;
    return;
bb_2_if_then: ;
    __free_buffer(((void *)((this)->_data)));
    (this)->_data = nullptr;
bb_3_if_end: ;
    goto bb_1_exit;
}

int32_t Vector_op__idx__i32_2923(struct cxy_Vector_2907__i32 * this, int32_t index) {
    int32_t __ret = 0;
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
    __ret = ((this)->_data)[index];
    goto bb_1_exit;
}

uint64_t Vector_size__u32_2944(struct cxy_Vector_2907__u32 * this) {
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

bool Vector_empty__BoundsThread_3620_2945(struct cxy_Vector_2907__BoundsThread_3620 * this) {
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

bool Vector_empty__CaptureThread_3623_2945(struct cxy_Vector_2907__CaptureThread_3623 * this) {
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

void Vector_grow__OnePassFrame_3677_2913(struct cxy_Vector_2907__OnePassFrame_3677 * this) {
    uint64_t v1_newCap = 0;
    uint64_t __t0 = 0;
    uint64_t v3_es = 0;
    bool __t1 = 0;
    struct cxy_OnePassFrame_3677 * v5_newData = nullptr;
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
    v3_es = Vector_elemSize__OnePassFrame_3677_2912(this);
    if ((v3_es) == (0ULL)) goto bb_8_sc_short;
    __t1 = ((v1_newCap) <= (__cxy_udiv64(((~(0ULL))), (v3_es), "stdlib/vector.cxy", 33ULL)));
    goto bb_9_sc_merge;
bb_8_sc_short: ;
    __t1 = true;
bb_9_sc_merge: ;
    __cxy_assert(__t1, "stdlib/vector.cxy", 39ULL, 13ULL);
    __t2 = __realloc_buffer(((void *)((this)->_data)), ((v3_es) * (v1_newCap)));
    v5_newData = ((struct cxy_OnePassFrame_3677 *)(__t2));
    if ((v3_es) > (0ULL)) goto bb_10_if_then; else goto bb_11_if_end;
bb_10_if_then: ;
    __cxy_assert(((v5_newData) != (nullptr)), "stdlib/vector.cxy", 42ULL, 17ULL);
bb_11_if_end: ;
    (this)->_data = v5_newData;
    (this)->_capacity = v1_newCap;
    goto bb_3_if_end;
}

uint64_t Vector_elemSize__u32_2912(struct cxy_Vector_2907__u32 * this) {
    uint64_t __ret = 0;
    __ret = sizeof(uint32_t);
    return __ret;
}

uint64_t Vector_elemSize__ClosureFrame_3626_2912(struct cxy_Vector_2907__ClosureFrame_3626 * this) {
    uint64_t __ret = 0;
    __ret = sizeof(struct cxy_ClosureFrame_3626);
    return __ret;
}

bool Atomic_exchange__bool_3231(struct cxy_Atomic_3225__bool * this, bool value, cxy_MemoryOrder_3218 order) {
    bool __ret = 0;
    bool __t0 = 0;
    __t0 = __atomic_exchange_n((&((this)->_value)), value, ((int32_t)(order)));
    __ret = __t0;
    return __ret;
}

#if defined(__clang__)
#pragma clang diagnostic pop
#elif defined(__GNUC__)
#pragma GCC diagnostic pop
#else
#error "Unsupported compiler"
#endif

