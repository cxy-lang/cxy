#include "common.h"
static void String_clear_259(struct cxy_String_244 * this);
static bool isdir_4137(struct __cxy_un_string_strview_178_String_244_Path_4102 path);
static struct __cxy_res_void mkdirs_4142(struct __cxy_un_string_strview_178_String_244_Path_4102 path, uint16_t mode);
static bool isfile_4136(struct __cxy_un_string_strview_178_String_244_Path_4102 path);
static bool __cxy_closure_0(void * __env, char * p);
static bool withNullTermination__bool_4134(struct cxy_strview_178 * s, struct __cxy_cl_fn_p_char__bool fn);
static struct cxy_Path_4102 expand_4132(struct __cxy_un_string_strview_178_String_244_Path_4102 path);
static struct cxy_strview_178 stripTrailingSep_4101(struct cxy_strview_178 s);
static bool exists_4135(struct __cxy_un_string_strview_178_String_244_Path_4102 path);
static struct __cxy_un_string_strview_178_String_244_Path_4102 dirname_4139(struct __cxy_un_string_strview_178_String_244_Path_4102 path);
static struct __cxy_res_void mkdir_4141(struct __cxy_un_string_strview_178_String_244_Path_4102 path, uint16_t mode);
static bool __cxy_closure_1(void * __env, char * p);
static struct cxy_Path_4102 homedir_4131(void);
static bool Path_op__truthy_4111(struct cxy_Path_4102 * this);
static struct cxy_Path_4102 Path_op__div_4108(struct cxy_Path_4102 * this, struct cxy_strview_178 suffix);
static bool __cxy_closure_2(void * __env, char * p);
static struct __cxy_opt_u64 strview_rfind_227(struct cxy_strview_178 * this, struct cxy_strview_178 part);
static int32_t __cxy_closure_3(void * __env, char * p);
static void Path_op__init_4104(struct cxy_Path_4102 * this);
static bool Path_empty_4119(struct cxy_Path_4102 * this);

void String_op__deinit_254(struct cxy_String_244 * this) {
    String_clear_259(this);
    return;
}

struct cxy_strview_178 strview_op__copy_202(struct cxy_strview_178 * this) {
    struct cxy_strview_178 __ret = {0};
    struct cxy_strview_178 __t0 = {0};
    __t0 = ((struct cxy_strview_178){0});
    strview_op__init_183((&(__t0)), (this)->s, (this)->_size);
    __ret = __t0;
    return __ret;
}

void __dtor_cxy_Vector_2907__Inst_3582(void * obj) {
    struct cxy_Vector_2907__Inst_3582 * self = nullptr;
    self = ((struct cxy_Vector_2907__Inst_3582 *)(obj));
    Vector_op__deinit__Inst_3582_2916(self);
    return;
}

void __dtor___cxy_res_String_244(struct __cxy_res_String_244 * self) {
    if (((self)->tag) == (0)) goto bb_1_if_then; else goto bb_2_if_else;
bb_1_if_then: ;
    __smart_ptr_drop(((void *)(((self)->val)._0)));
    (self)->tag = 2;
    goto bb_4_exit;
bb_2_if_else: ;
    if (((self)->tag) == (1)) goto bb_3_if_then; else goto bb_4_exit;
bb_3_if_then: ;
    __smart_ptr_drop(((self)->val)._1);
    (self)->tag = 2;
bb_4_exit: ;
    return;
}

static void String_clear_259(struct cxy_String_244 * this) {
    if (((this)->_data) != (nullptr)) goto bb_2_if_then; else goto bb_3_if_end;
bb_1_exit: ;
    return;
bb_2_if_then: ;
    __free_buffer((this)->_data);
    (this)->_data = nullptr;
    (this)->_capacity = 0ULL;
    (this)->_size = 0ULL;
bb_3_if_end: ;
    goto bb_1_exit;
}

void OutputStream_appendString_235(struct cxy_OutputStream_233 * this, char * s) {
    uint64_t __t0 = 0;
    if ((s) != (nullptr)) goto bb_2_if_then; else goto bb_3_if_end;
bb_1_exit: ;
    return;
bb_2_if_then: ;
    __t0 = strlen(s);
    ((((struct cxy_OutputStream_233 *)(this)))->__vptr)->append(((void *)(this)), ((void *)(s)), __t0);
bb_3_if_end: ;
    goto bb_1_exit;
}

void __dtor_cxy_Path_4102(struct cxy_Path_4102 * obj) {
    struct cxy_Path_4102 * self = nullptr;
    self = obj;
    __smart_ptr_drop(((void *)((self)->path)));
    return;
}

struct cxy_Path_4102 __copy_cxy_Path_4102(struct cxy_Path_4102 * src) {
    struct cxy_Path_4102 res = {0};
    res = (*(src));
    (res).path = ((struct cxy_String_244 *)__smart_ptr_get((sptr)((src)->path)));
    return res;
}

char * strerr_94(void) {
    char * __ret = nullptr;
    int32_t * __t0 = nullptr;
    char * __t1 = nullptr;
    __t0 = __error();
    __t1 = strerror((*(__t0)));
    __ret = __t1;
    return __ret;
}

void Exception_push_142(struct cxy_Exception_137 * this, char * mod, char * cls, char * fun, char * path, uint64_t line) {
    if (((this)->stackTrace) == (nullptr)) goto bb_2_if_then; else goto bb_3_if_end;
bb_1_exit: ;
    return;
bb_2_if_then: ;
    (this)->stackTrace = __cxy_stack_trace_alloc();
bb_3_if_end: ;
    __cxy_stack_trace_push((this)->stackTrace, mod, cls, fun, path, line);
    goto bb_1_exit;
}

void __dtor___cxy_cl_fn_p_void_p_RegexCharClass_3749__i32(struct __cxy_cl_fn_p_void_p_RegexCharClass_3749__i32 * self) {
    if (((self)->dtor) != (nullptr)) goto bb_1_if_then; else goto bb_2_exit;
bb_1_if_then: ;
    (self)->dtor((self)->env);
    (self)->env = nullptr;
    (self)->dtor = nullptr;
bb_2_exit: ;
    return;
}

struct __cxy_cl_fn_p_void_p_RegexCharClass_3749__i32 __copy___cxy_cl_fn_p_void_p_RegexCharClass_3749__i32(struct __cxy_cl_fn_p_void_p_RegexCharClass_3749__i32 * src) {
    if (((src)->dtor) != (nullptr)) goto bb_1_if_then; else goto bb_3_exit;
bb_1_if_then: ;
    if (((src)->env) != (nullptr)) goto bb_2_if_then; else goto bb_3_exit;
bb_2_if_then: ;
    __smart_ptr_get((src)->env);
bb_3_exit: ;
    return (*(src));
}

struct cxy_strview_178 String_s_303(struct cxy_String_244 * this) {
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

char * __vt_thunk_RegexError_what_3555_127(void * __p0) {
    return ((char *)(RegexError_what_3555(__p0)));
}

void OutputStream_appendSignedInt_237(struct cxy_OutputStream_233 * this, int128_t num) {
    char v2_buf[64] = {0};
    uint64_t v3_len = 0;
    v3_len = sputi128(num, v2_buf, 64);
    ((((struct cxy_OutputStream_233 *)(this)))->__vptr)->append(((void *)(this)), ((void *)(v2_buf)), v3_len);
    return;
}

uint64_t String_size_297(struct cxy_String_244 * this) {
    uint64_t __ret = 0;
    __ret = (this)->_size;
    return __ret;
}

void String_op__init_251(struct cxy_String_244 * this, char * str, uint64_t len) {
    ((((struct cxy_String_244 *)(this)))->__vptr)->append(((void *)(this)), str, len);
    return;
}

void OutputStream_appendUnSignedInt_238(struct cxy_OutputStream_233 * this, uint128_t num) {
    char v2_buf[64] = {0};
    uint64_t v3_len = 0;
    v3_len = sputu128(num, v2_buf, 64);
    ((((struct cxy_OutputStream_233 *)(this)))->__vptr)->append(((void *)(this)), ((void *)(v2_buf)), v3_len);
    return;
}

void __dtor_cxy_IOError_2963(void * obj) {
    struct cxy_IOError_2963 * self = nullptr;
    self = ((struct cxy_IOError_2963 *)(obj));
    __dtor_cxy_Exception_137(((void *)(self)));
    __smart_ptr_drop(((void *)((self)->msg)));
    return;
}

void String_resize_258(struct cxy_String_244 * this, uint64_t newSize) {
    __cxy_assert((((this)->_capacity) >= (newSize)), "__builtins.cxy", 1508ULL, 9ULL);
    (this)->_size = newSize;
    if (((this)->_data) != (nullptr)) goto bb_2_if_then; else goto bb_3_if_end;
bb_1_exit: ;
    return;
bb_2_if_then: ;
    ((this)->_data)[(this)->_size] = 0;
bb_3_if_end: ;
    goto bb_1_exit;
}

static struct __cxy_opt_u64 strview_rfind_227(struct cxy_strview_178 * this, struct cxy_strview_178 part) {
    struct __cxy_opt_u64 __ret = {0};
    bool __t0 = 0;
    struct __cxy_opt_u64 __t1 = {0};
    struct __cxy_opt_u64 __t2 = {0};
    __t0 = strview_empty_206((&(part)));
    if (__t0) goto bb_2_if_then; else goto bb_3_if_end;
bb_1_exit: ;
    return __ret;
bb_2_if_then: ;
    __ret = ((struct __cxy_opt_u64){1, (this)->_size});
    goto bb_1_exit;
bb_3_if_end: ;
    if (((this)->_size) < ((part)._size)) goto bb_4_if_then; else goto bb_5_if_end;
bb_4_if_then: ;
    __ret = ((struct __cxy_opt_u64){0});
    goto bb_1_exit;
bb_5_if_end: ;
    if (((part)._size) == (1ULL)) goto bb_6_if_then; else goto bb_7_if_end;
bb_6_if_then: ;
    __t1 = strview_rIndexOf_219(this, ((part).s)[0LL]);
    __ret = __t1;
    goto bb_1_exit;
bb_7_if_end: ;
    __t2 = _strviewTwoWay_174(((uint8_t *)((this)->s)), (this)->_size, ((uint8_t *)((part).s)), (part)._size, true, false);
    __ret = __t2;
    goto bb_1_exit;
}

struct __cxy_tup_u64_u64 _strviewMaxSuffix_173(uint8_t * pat, uint64_t m, bool revOrder, bool reverse, bool ignoreCase) {
    struct __cxy_tup_u64_u64 __ret = {0};
    int64_t v6_ms = 0;
    int64_t v7_j = 0;
    int64_t v8_k = 0;
    int64_t v9_p = 0;
    int64_t v10_mi = 0;
    uint8_t v11_a = 0;
    uint8_t v12_b = 0;
    bool __t0 = 0;
    v6_ms = (-(1LL));
    v7_j = 0LL;
    v8_k = 1LL;
    v9_p = 1LL;
    v10_mi = ((int64_t)(m));
    goto bb_2_while_cond;
bb_1_exit: ;
    return __ret;
bb_2_while_cond: ;
    if ((((v7_j) + (v8_k))) < (v10_mi)) goto bb_3_while_body; else goto bb_4_while_end;
bb_3_while_body: ;
    v11_a = _strviewByte_172(pat, m, ((uint64_t)(((v7_j) + (v8_k)))), reverse, ignoreCase);
    v12_b = _strviewByte_172(pat, m, ((uint64_t)(((v6_ms) + (v8_k)))), reverse, ignoreCase);
    if (revOrder) goto bb_8_tern_then; else goto bb_9_tern_else;
bb_4_while_end: ;
    __ret = ((struct __cxy_tup_u64_u64){((uint64_t)(((v6_ms) + (1LL)))), ((uint64_t)(v9_p))});
    goto bb_1_exit;
bb_5_if_then: ;
    v7_j = ((v7_j) + (v8_k));
    v8_k = 1LL;
    v9_p = ((v7_j) - (v6_ms));
    goto bb_7_if_end;
bb_6_if_else: ;
    if ((v11_a) == (v12_b)) goto bb_11_if_then; else goto bb_12_if_else;
bb_7_if_end: ;
    goto bb_2_while_cond;
bb_8_tern_then: ;
    __t0 = ((v11_a) > (v12_b));
    goto bb_10_tern_merge;
bb_9_tern_else: ;
    __t0 = ((v11_a) < (v12_b));
bb_10_tern_merge: ;
    if (__t0) goto bb_5_if_then; else goto bb_6_if_else;
bb_11_if_then: ;
    if ((v8_k) != (v9_p)) goto bb_14_if_then; else goto bb_15_if_else;
bb_12_if_else: ;
    v6_ms = v7_j;
    v7_j = ((v6_ms) + (1LL));
    v8_k = 1LL;
    v9_p = 1LL;
bb_13_if_end: ;
    goto bb_7_if_end;
bb_14_if_then: ;
    ((v8_k)++);
    goto bb_16_if_end;
bb_15_if_else: ;
    v7_j = ((v7_j) + (v9_p));
    v8_k = 1LL;
bb_16_if_end: ;
    goto bb_13_if_end;
}

uint8_t _asciiLower_170(uint8_t c) {
    uint8_t __ret = 0;
    uint8_t __t0 = 0;
    bool __t1 = 0;
    if ((c) >= (65ULL)) goto bb_5_sc_rhs; else goto bb_6_sc_short;
bb_1_exit: ;
    return __ret;
bb_2_tern_then: ;
    __t0 = ((c) + (32ULL));
    goto bb_4_tern_merge;
bb_3_tern_else: ;
    __t0 = c;
bb_4_tern_merge: ;
    __ret = __t0;
    goto bb_1_exit;
bb_5_sc_rhs: ;
    __t1 = ((c) <= (90ULL));
    goto bb_7_sc_merge;
bb_6_sc_short: ;
    __t1 = false;
bb_7_sc_merge: ;
    if (__t1) goto bb_2_tern_then; else goto bb_3_tern_else;
}

void __cxy_init_g_31(void) {
    g_SysConfPageSize_371 = sysconf(29);
    return;
}

bool dirExists_4085(struct cxy_strview_178 p) {
    bool __ret = 0;
    bool __t0 = 0;
    struct cxy_String_244 * v3_s = {0};
    struct cxy_String_244 * __t1 = {0};
    bool __t2 = 0;
    bool __drop_0 = 0;
    __drop_0 = false;
    __t0 = strview_empty_206((&(p)));
    if (__t0) goto bb_2_if_then; else goto bb_3_if_end;
bb_1_exit: ;
    if (__drop_0) {
        __smart_ptr_drop((sptr)v3_s);
    }
    __drop_0 = false;
    return __ret;
bb_2_if_then: ;
    __ret = false;
    goto bb_1_exit;
bb_3_if_end: ;
    __t1 = ((struct cxy_String_244 *)__mm_alloc(&__ti_cxy_String_244, nullptr));
    (__t1)->__vptr = (&(g_vt_cxy_String_244));
    String_op__init_252(__t1, p);
    v3_s = __t1;
    __t1 = nullptr;
    __drop_0 = true;
    __t2 = isdir_4137(((struct __cxy_un_string_strview_178_String_244_Path_4102){3, ((union __cxy_u_un_string_strview_178_String_244_Path_4102){._3 = ((struct cxy_String_244 *)__smart_ptr_get((sptr)(v3_s)))})}));
    __ret = __t2;
    goto bb_1_exit;
}

bool mkdirp_4087(struct cxy_strview_178 p) {
    bool __ret = 0;
    bool __t0 = 0;
    bool __t1 = 0;
    struct cxy_String_244 * v4_s = {0};
    struct cxy_String_244 * __t2 = {0};
    struct __cxy_res_void __t3 = {0};
    bool __drop_0 = 0;
    __attribute__((unused)) bool __drop_1 = 0;
    __drop_0 = false;
    __drop_1 = false;
    __t0 = strview_empty_206((&(p)));
    if (__t0) goto bb_2_if_then; else goto bb_3_if_end;
bb_1_exit: ;
    if (__drop_1) {
        __dtor___cxy_res_void(&__t3);
    }
    __drop_1 = false;
    if (__drop_0) {
        __smart_ptr_drop((sptr)v4_s);
    }
    __drop_0 = false;
    return __ret;
bb_2_if_then: ;
    __ret = false;
    goto bb_1_exit;
bb_3_if_end: ;
    __t1 = dirExists_4085(p);
    if (__t1) goto bb_4_if_then; else goto bb_5_if_end;
bb_4_if_then: ;
    __ret = true;
    goto bb_1_exit;
bb_5_if_end: ;
    __t2 = ((struct cxy_String_244 *)__mm_alloc(&__ti_cxy_String_244, nullptr));
    (__t2)->__vptr = (&(g_vt_cxy_String_244));
    String_op__init_252(__t2, p);
    v4_s = __t2;
    __t2 = nullptr;
    __drop_0 = true;
    __t3 = mkdirs_4142(((struct __cxy_un_string_strview_178_String_244_Path_4102){3, ((union __cxy_u_un_string_strview_178_String_244_Path_4102){._3 = ((struct cxy_String_244 *)__smart_ptr_get((sptr)(v4_s)))})}), 511ULL);
    __drop_1 = true;
    if (((__t3).tag) == (0)) goto bb_6_catch_ok; else goto bb_7_catch_err;
bb_6_catch_ok: ;
    goto bb_8_catch_end;
bb_7_catch_err: ;
    __ret = false;
    goto bb_1_exit;
bb_8_catch_end: ;
    __ret = true;
    goto bb_1_exit;
}

bool fileExists_4084(struct cxy_strview_178 p) {
    bool __ret = 0;
    bool __t0 = 0;
    struct cxy_String_244 * v3_s = {0};
    struct cxy_String_244 * __t1 = {0};
    bool __t2 = 0;
    bool __drop_0 = 0;
    __drop_0 = false;
    __t0 = strview_empty_206((&(p)));
    if (__t0) goto bb_2_if_then; else goto bb_3_if_end;
bb_1_exit: ;
    if (__drop_0) {
        __smart_ptr_drop((sptr)v3_s);
    }
    __drop_0 = false;
    return __ret;
bb_2_if_then: ;
    __ret = false;
    goto bb_1_exit;
bb_3_if_end: ;
    __t1 = ((struct cxy_String_244 *)__mm_alloc(&__ti_cxy_String_244, nullptr));
    (__t1)->__vptr = (&(g_vt_cxy_String_244));
    String_op__init_252(__t1, p);
    v3_s = __t1;
    __t1 = nullptr;
    __drop_0 = true;
    __t2 = isfile_4136(((struct __cxy_un_string_strview_178_String_244_Path_4102){3, ((union __cxy_u_un_string_strview_178_String_244_Path_4102){._3 = ((struct cxy_String_244 *)__smart_ptr_get((sptr)(v3_s)))})}));
    __ret = __t2;
    goto bb_1_exit;
}

static bool isdir_4137(struct __cxy_un_string_strview_178_String_244_Path_4102 path) {
    bool __ret = 0;
    struct cxy_strview_178 v2_spath = {0};
    bool __t0 = 0;
    bool __t1 = 0;
    v2_spath = cast__strview_178_4129((&(path)));
    __t0 = strview_empty_206((&(v2_spath)));
    if (__t0) goto bb_2_if_then; else goto bb_3_if_end;
bb_1_exit: ;
    __dtor___cxy_un_string_strview_178_String_244_Path_4102(&path);
    return __ret;
bb_2_if_then: ;
    __ret = false;
    goto bb_1_exit;
bb_3_if_end: ;
    __t1 = withNullTermination__bool_4134((&(v2_spath)), ((struct __cxy_cl_fn_p_char__bool){nullptr, __cxy_closure_0, nullptr}));
    __ret = __t1;
    goto bb_1_exit;
}

uint64_t Vector_elemSize__p_char_2912(struct cxy_Vector_2907__p_char * this) {
    uint64_t __ret = 0;
    __ret = sizeof(char *);
    return __ret;
}

void Vector_clear__Inst_3582_2915(struct cxy_Vector_2907__Inst_3582 * this) {
    (this)->_size = 0ULL;
    return;
}

void Vector_op__init__Span_3592_2914(struct cxy_Vector_2907__Span_3592 * this, uint64_t initialSize) {
    uint64_t v2_es = 0;
    bool __t0 = 0;
    void * __t1 = nullptr;
    (this)->_size = 0ULL;
    (this)->_capacity = initialSize;
    if (((this)->_capacity) > (0ULL)) goto bb_2_if_then; else goto bb_3_if_else;
bb_1_exit: ;
    return;
bb_2_if_then: ;
    v2_es = Vector_elemSize__Span_3592_2912(this);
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
    (this)->_data = ((struct cxy_Span_3592 *)(__t1));
    if ((v2_es) > (0ULL)) goto bb_8_if_then; else goto bb_9_if_end;
bb_8_if_then: ;
    __cxy_assert((((this)->_data) != (nullptr)), "stdlib/vector.cxy", 62ULL, 17ULL);
bb_9_if_end: ;
    goto bb_4_if_end;
}

static struct __cxy_res_void mkdirs_4142(struct __cxy_un_string_strview_178_String_244_Path_4102 path, uint16_t mode) {
    struct __cxy_res_void __ret = {0};
    struct cxy_Path_4102 v3_full = {0};
    struct cxy_Path_4102 v4_clean = {0};
    struct cxy_Path_4102 __t0 = {0};
    struct cxy_strview_178 __t1 = {0};
    struct cxy_strview_178 __t2 = {0};
    bool __t3 = 0;
    struct __cxy_un_string_strview_178_String_244_Path_4102 v9_base = {0};
    struct cxy_strview_178 v10_sbase = {0};
    struct cxy_strview_178 v11_spath = {0};
    bool __t4 = 0;
    struct __cxy_res_void __t6 = {0};
    void * __t7 = nullptr;
    struct __cxy_res_void __t8 = {0};
    bool __drop_0 = 0;
    __drop_0 = false;
    v3_full = expand_4132(__copy___cxy_un_string_strview_178_String_244_Path_4102(&(path)));
    __t0 = ((struct cxy_Path_4102){0});
    __defaults_init_cxy_Path_4102((&(__t0)));
    __t1 = Path_s_4117((&(v3_full)));
    __t2 = stripTrailingSep_4101(__t1);
    Path_op__init_4107((&(__t0)), __t2);
    v4_clean = __t0;
    memset(&__t0, 0, sizeof(__t0));
    __t3 = exists_4135(((struct __cxy_un_string_strview_178_String_244_Path_4102){4, ((union __cxy_u_un_string_strview_178_String_244_Path_4102){._4 = __copy_cxy_Path_4102(&(v4_clean))})}));
    if (!(__t3)) goto bb_2_if_then; else goto bb_3_if_end;
bb_1_exit: ;
    __dtor_cxy_Path_4102(&v4_clean);
    __dtor_cxy_Path_4102(&v3_full);
    __dtor___cxy_un_string_strview_178_String_244_Path_4102(&path);
    return __ret;
bb_2_if_then: ;
    v9_base = dirname_4139(((struct __cxy_un_string_strview_178_String_244_Path_4102){4, ((union __cxy_u_un_string_strview_178_String_244_Path_4102){._4 = __copy_cxy_Path_4102(&(v4_clean))})}));
    v10_sbase = cast__strview_178_4129((&(v9_base)));
    v11_spath = Path_s_4117((&(v4_clean)));
    __t3 = strview_empty_206((&(v10_sbase)));
    if (!(__t3)) goto bb_6_sc_rhs; else goto bb_7_sc_short;
bb_3_if_end: ;
    __ret = ((struct __cxy_res_void){0, ((union __cxy_u_res_void){._0 = 0})});
    goto bb_1_exit;
bb_4_if_then: ;
    __t6 = mkdirs_4142(__copy___cxy_un_string_strview_178_String_244_Path_4102(&(v9_base)), mode);
    __drop_0 = true;
    if (((__t6).tag) != (0)) goto bb_9_prop_err; else goto bb_10_prop_ok;
bb_5_if_end: ;
    __t8 = mkdir_4141(((struct __cxy_un_string_strview_178_String_244_Path_4102){4, ((union __cxy_u_un_string_strview_178_String_244_Path_4102){._4 = __copy_cxy_Path_4102(&(v4_clean))})}), mode);
    if (((__t8).tag) != (0)) goto bb_11_prop_err; else goto bb_12_prop_ok;
bb_6_sc_rhs: ;
    __t4 = strview_op__neq_189((&(v11_spath)), (&(v10_sbase)));
    goto bb_8_sc_merge;
bb_7_sc_short: ;
    __t4 = false;
bb_8_sc_merge: ;
    if (__t4) goto bb_4_if_then; else goto bb_5_if_end;
bb_9_prop_err: ;
    __t7 = ((__t6).val)._1;
    (__t6).tag = 2;
    Exception_push_142(((struct cxy_Exception_137 *)(__t7)), "path", "", "mkdirs", "stdlib/path.cxy", 438ULL);
    __ret = ((struct __cxy_res_void){1, ((union __cxy_u_res_void){._1 = __t7})});
    __dtor___cxy_res_void(&__t6);
    __drop_0 = false;
    __dtor___cxy_un_string_strview_178_String_244_Path_4102(&v9_base);
    goto bb_1_exit;
bb_10_prop_ok: ;
    goto bb_5_if_end;
bb_11_prop_err: ;
    __t7 = ((__t8).val)._1;
    (__t8).tag = 2;
    Exception_push_142(((struct cxy_Exception_137 *)(__t7)), "path", "", "mkdirs", "stdlib/path.cxy", 439ULL);
    __ret = ((struct __cxy_res_void){1, ((union __cxy_u_res_void){._1 = __t7})});
    __dtor___cxy_res_void(&__t8);
    if (__drop_0) {
        __dtor___cxy_res_void(&__t6);
    }
    __drop_0 = false;
    __dtor___cxy_un_string_strview_178_String_244_Path_4102(&v9_base);
    goto bb_1_exit;
bb_12_prop_ok: ;
    __dtor___cxy_res_void(&__t8);
    if (__drop_0) {
        __dtor___cxy_res_void(&__t6);
    }
    __drop_0 = false;
    __dtor___cxy_un_string_strview_178_String_244_Path_4102(&v9_base);
    goto bb_3_if_end;
}

static bool isfile_4136(struct __cxy_un_string_strview_178_String_244_Path_4102 path) {
    bool __ret = 0;
    struct cxy_strview_178 v2_spath = {0};
    bool __t0 = 0;
    bool __t1 = 0;
    v2_spath = cast__strview_178_4129((&(path)));
    __t0 = strview_empty_206((&(v2_spath)));
    if (__t0) goto bb_2_if_then; else goto bb_3_if_end;
bb_1_exit: ;
    __dtor___cxy_un_string_strview_178_String_244_Path_4102(&path);
    return __ret;
bb_2_if_then: ;
    __ret = false;
    goto bb_1_exit;
bb_3_if_end: ;
    __t1 = withNullTermination__bool_4134((&(v2_spath)), ((struct __cxy_cl_fn_p_char__bool){nullptr, __cxy_closure_1, nullptr}));
    __ret = __t1;
    goto bb_1_exit;
}

static bool __cxy_closure_0(void * __env, char * p) {
    bool __ret = 0;
    struct stat v3_s = {0};
    int32_t __t0 = 0;
    int32_t __t1 = 0;
    v3_s = ((struct stat){0});
    __t0 = stat_2969(((char *)(p)), (&(v3_s)));
    if ((__t0) != (0)) goto bb_2_if_then; else goto bb_3_if_end;
bb_1_exit: ;
    return __ret;
bb_2_if_then: ;
    __ret = false;
    goto bb_1_exit;
bb_3_if_end: ;
    if (((((v3_s).st_mode) & (61440))) == (16384)) goto bb_4_if_then; else goto bb_5_if_end;
bb_4_if_then: ;
    __ret = true;
    goto bb_1_exit;
bb_5_if_end: ;
    if (((((v3_s).st_mode) & (61440))) == (40960)) goto bb_6_if_then; else goto bb_7_if_end;
bb_6_if_then: ;
    __t1 = lstat_2971(((char *)(p)), (&(v3_s)));
    if ((__t1) != (0)) goto bb_8_if_then; else goto bb_9_if_end;
bb_7_if_end: ;
    __ret = false;
    goto bb_1_exit;
bb_8_if_then: ;
    __ret = false;
    goto bb_1_exit;
bb_9_if_end: ;
    __ret = (((((v3_s).st_mode) & (61440))) == (16384));
    goto bb_1_exit;
}

static inline bool withNullTermination__bool_4134(struct cxy_strview_178 * s, struct __cxy_cl_fn_p_char__bool fn) {
    bool __ret = 0;
    uint64_t __t0 = 0;
    char v4_p[1024] = {0};
    struct cxy_String_244 * v10_heap = {0};
    struct cxy_String_244 * __t6 = {0};
    char * __t7 = nullptr;
    bool __t10 = 0;
    __t0 = strview_size_203(s);
    if ((__t0) < (1024ULL)) goto bb_2_if_then; else goto bb_3_if_else;
bb_1_exit: ;
    __dtor___cxy_cl_fn_p_char__bool(&fn);
    return __ret;
bb_2_if_then: ;
    memset(v4_p, 0, sizeof(v4_p));
    __t0 = strview_size_203(s);
    if ((__t0) > (0ULL)) goto bb_5_if_then; else goto bb_6_if_end;
bb_3_if_else: ;
    __t6 = ((struct cxy_String_244 *)__mm_alloc(&__ti_cxy_String_244, nullptr));
    (__t6)->__vptr = (&(g_vt_cxy_String_244));
    __t7 = strview_data_204(s);
    __t0 = strview_size_203(s);
    String_op__init_251(__t6, __t7, __t0);
    v10_heap = __t6;
    __t6 = nullptr;
    __t7 = String_op__str_301(v10_heap);
    __t10 = (fn).fn((fn).env, ((char *)(__t7)));
    __ret = __t10;
    __smart_ptr_drop((sptr)v10_heap);
    goto bb_1_exit;
    goto bb_1_exit;
bb_5_if_then: ;
    __t7 = strview_data_204(s);
    __t0 = strview_size_203(s);
    memcpy(((void *)(v4_p)), ((void *)(__t7)), __t0);
bb_6_if_end: ;
    __t0 = strview_size_203(s);
    (v4_p)[__cxy_bounds_check((uint64_t)(__t0), 1024ULL, "stdlib/path.cxy", 289ULL)] = 0;
    __t10 = (fn).fn((fn).env, ((char *)(v4_p)));
    __ret = __t10;
    goto bb_1_exit;
}

struct cxy_Inst_3582 * Vector_op__idx__Inst_3582_2923(struct cxy_Vector_2907__Inst_3582 * this, int32_t index) {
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
    __cxy_check(__t0, "stdlib/vector.cxy", 176ULL, 9ULL);
    __ret = (&(((this)->_data)[index]));
    goto bb_1_exit;
}

static struct cxy_Path_4102 expand_4132(struct __cxy_un_string_strview_178_String_244_Path_4102 path) {
    struct cxy_Path_4102 __ret = {0};
    struct cxy_strview_178 v2_spath = {0};
    struct cxy_Path_4102 v3_ppath = {0};
    bool __t0 = 0;
    struct cxy_strview_178 __t1 = {0};
    bool __t2 = 0;
    struct cxy_Path_4102 v7_home = {0};
    uint64_t v8_i = 0;
    bool __t3 = 0;
    uint64_t __t4 = 0;
    bool __t5 = 0;
    bool __drop_0 = 0;
    __attribute__((unused)) bool __drop_1 = 0;
    __drop_0 = false;
    __drop_1 = false;
    v2_spath = cast__strview_178_4129((&(path)));
    v3_ppath = cast__Path_4102_4129((&(path)));
    __drop_0 = true;
    __t1 = ((struct cxy_strview_178){"~", 1ULL});
    if (strview_op__neq_189((&(v2_spath)), (&(__t1)))) goto bb_4_sc_rhs; else goto bb_5_sc_short;
bb_1_exit: ;
    if (__drop_1) {
        __dtor_cxy_Path_4102(&v7_home);
    }
    __drop_1 = false;
    if (__drop_0) {
        __dtor_cxy_Path_4102(&v3_ppath);
    }
    __drop_0 = false;
    __dtor___cxy_un_string_strview_178_String_244_Path_4102(&path);
    return __ret;
bb_2_if_then: ;
    __drop_0 = false;
    __ret = v3_ppath;
    memset(&v3_ppath, 0, sizeof(v3_ppath));
    goto bb_1_exit;
bb_3_if_end: ;
    v7_home = homedir_4131();
    __drop_1 = true;
    if (!(Path_op__truthy_4111((&(v7_home))))) goto bb_7_if_then; else goto bb_8_if_end;
bb_4_sc_rhs: ;
    __t2 = strview_startswith_221((&(v2_spath)), ((struct cxy_strview_178){"~/", 2ULL}));
    __t0 = (!(__t2));
    goto bb_6_sc_merge;
bb_5_sc_short: ;
    __t0 = false;
bb_6_sc_merge: ;
    if (__t0) goto bb_2_if_then; else goto bb_3_if_end;
bb_7_if_then: ;
    __drop_0 = false;
    __ret = v3_ppath;
    memset(&v3_ppath, 0, sizeof(v3_ppath));
    goto bb_1_exit;
bb_8_if_end: ;
    v8_i = 1ULL;
bb_9_while_cond: ;
    __t4 = strview_size_203((&(v2_spath)));
    if ((v8_i) < (__t4)) goto bb_12_sc_rhs; else goto bb_13_sc_short;
bb_10_while_body: ;
    ((v8_i)++);
    goto bb_9_while_cond;
bb_11_while_end: ;
    v2_spath = strview_substr_208((&(v2_spath)), v8_i, (-(1LL)));
    __t5 = strview_empty_206((&(v2_spath)));
    if (__t5) goto bb_15_if_then; else goto bb_16_if_end;
bb_12_sc_rhs: ;
    __t3 = ((strview_op__idx_200((&(v2_spath)), v8_i)) == (((char)(47))));
    goto bb_14_sc_merge;
bb_13_sc_short: ;
    __t3 = false;
bb_14_sc_merge: ;
    if (__t3) goto bb_10_while_body; else goto bb_11_while_end;
bb_15_if_then: ;
    __drop_1 = false;
    __ret = v7_home;
    memset(&v7_home, 0, sizeof(v7_home));
    goto bb_1_exit;
bb_16_if_end: ;
    __ret = Path_op__div_4108((&(v7_home)), v2_spath);
    goto bb_1_exit;
}

struct cxy_strview_178 Path_s_4117(struct cxy_Path_4102 * this) {
    struct cxy_strview_178 __ret = {0};
    struct cxy_strview_178 __t0 = {0};
    __t0 = String_s_303((this)->path);
    __ret = __t0;
    return __ret;
}

static struct cxy_strview_178 stripTrailingSep_4101(struct cxy_strview_178 s) {
    struct cxy_strview_178 __ret = {0};
    uint64_t v2_n = 0;
    bool __t0 = 0;
    struct cxy_strview_178 __t1 = {0};
    v2_n = strview_size_203((&(s)));
    goto bb_2_while_cond;
bb_1_exit: ;
    return __ret;
bb_2_while_cond: ;
    if ((v2_n) > (1ULL)) goto bb_5_sc_rhs; else goto bb_6_sc_short;
bb_3_while_body: ;
    ((v2_n)--);
    goto bb_2_while_cond;
bb_4_while_end: ;
    __t1 = strview_substr_208((&(s)), 0, ((int64_t)(v2_n)));
    __ret = __t1;
    goto bb_1_exit;
bb_5_sc_rhs: ;
    __t0 = ((strview_op__idx_200((&(s)), ((v2_n) - (1ULL)))) == (47));
    goto bb_7_sc_merge;
bb_6_sc_short: ;
    __t0 = false;
bb_7_sc_merge: ;
    if (__t0) goto bb_3_while_body; else goto bb_4_while_end;
}

void Path_op__init_4107(struct cxy_Path_4102 * this, struct cxy_strview_178 s) {
    struct cxy_String_244 * __t0 = {0};
    struct cxy_String_244 * * __t1 = nullptr;
    struct cxy_String_244 * __t2 = {0};
    struct cxy_String_244 * __t3 = {0};
    __t0 = ((struct cxy_String_244 *)__mm_alloc(&__ti_cxy_String_244, nullptr));
    (__t0)->__vptr = (&(g_vt_cxy_String_244));
    String_op__init_252(__t0, s);
    __t1 = (&((this)->path));
    __t2 = __t0;
    __t0 = nullptr;
    __t3 = (*(__t1));
    (*(__t1)) = __t2;
    __t2 = nullptr;
    __smart_ptr_drop((sptr)__t3);
    return;
}

static bool exists_4135(struct __cxy_un_string_strview_178_String_244_Path_4102 path) {
    bool __ret = 0;
    struct cxy_strview_178 v2_spath = {0};
    bool __t0 = 0;
    bool __t1 = 0;
    v2_spath = cast__strview_178_4129((&(path)));
    __t0 = strview_empty_206((&(v2_spath)));
    if (__t0) goto bb_2_if_then; else goto bb_3_if_end;
bb_1_exit: ;
    __dtor___cxy_un_string_strview_178_String_244_Path_4102(&path);
    return __ret;
bb_2_if_then: ;
    __ret = false;
    goto bb_1_exit;
bb_3_if_end: ;
    __t1 = withNullTermination__bool_4134((&(v2_spath)), ((struct __cxy_cl_fn_p_char__bool){nullptr, __cxy_closure_2, nullptr}));
    __ret = __t1;
    goto bb_1_exit;
}

static struct __cxy_un_string_strview_178_String_244_Path_4102 dirname_4139(struct __cxy_un_string_strview_178_String_244_Path_4102 path) {
    struct __cxy_un_string_strview_178_String_244_Path_4102 __ret = {0};
    struct cxy_strview_178 v2_orig = {0};
    struct cxy_strview_178 v3_spath = {0};
    struct cxy_strview_178 __t0 = {0};
    struct cxy_Path_4102 __t1 = {0};
    struct __cxy_opt_u64 v6_sep = {0};
    struct cxy_Path_4102 __t2 = {0};
    struct cxy_Path_4102 __t3 = {0};
    uint64_t __t4 = 0;
    uint64_t __t5 = 0;
    struct cxy_Path_4102 __t6 = {0};
    v2_orig = cast__strview_178_4129((&(path)));
    v3_spath = stripTrailingSep_4101(v2_orig);
    __t0 = ((struct cxy_strview_178){"/", 1ULL});
    if (strview_op__eq_188((&(v3_spath)), (&(__t0)))) goto bb_2_if_then; else goto bb_3_if_end;
bb_1_exit: ;
    __dtor___cxy_un_string_strview_178_String_244_Path_4102(&path);
    return __ret;
bb_2_if_then: ;
    __t1 = ((struct cxy_Path_4102){0});
    __defaults_init_cxy_Path_4102((&(__t1)));
    Path_op__init_4105((&(__t1)), "/");
    __ret = ((struct __cxy_un_string_strview_178_String_244_Path_4102){4, ((union __cxy_u_un_string_strview_178_String_244_Path_4102){._4 = __t1})});
    memset(&__t1, 0, sizeof(__t1));
    goto bb_1_exit;
bb_3_if_end: ;
    v6_sep = strview_rfind_227((&(v3_spath)), ((struct cxy_strview_178){"/", 1ULL}));
    if (((v6_sep).tag) != (0)) goto bb_4_if_then; else goto bb_5_if_end;
bb_4_if_then: ;
    __cxy_opt_unwrap_check((v6_sep).tag, "stdlib/path.cxy", 385ULL);
    if (((v6_sep).val) == (0ULL)) goto bb_6_if_then; else goto bb_7_if_end;
bb_5_if_end: ;
    __t4 = strview_size_203((&(v3_spath)));
    __t5 = strview_size_203((&(v2_orig)));
    if ((__t4) != (__t5)) goto bb_8_if_then; else goto bb_9_if_end;
bb_6_if_then: ;
    __t2 = ((struct cxy_Path_4102){0});
    __defaults_init_cxy_Path_4102((&(__t2)));
    Path_op__init_4105((&(__t2)), "/");
    __ret = ((struct __cxy_un_string_strview_178_String_244_Path_4102){4, ((union __cxy_u_un_string_strview_178_String_244_Path_4102){._4 = __t2})});
    memset(&__t2, 0, sizeof(__t2));
    goto bb_1_exit;
bb_7_if_end: ;
    __cxy_opt_unwrap_check((v6_sep).tag, "stdlib/path.cxy", 387ULL);
    v3_spath = strview_substr_208((&(v3_spath)), 0, ((int64_t)((v6_sep).val)));
    __t3 = ((struct cxy_Path_4102){0});
    __defaults_init_cxy_Path_4102((&(__t3)));
    Path_op__init_4107((&(__t3)), v3_spath);
    __ret = ((struct __cxy_un_string_strview_178_String_244_Path_4102){4, ((union __cxy_u_un_string_strview_178_String_244_Path_4102){._4 = __t3})});
    memset(&__t3, 0, sizeof(__t3));
    goto bb_1_exit;
bb_8_if_then: ;
    __t6 = ((struct cxy_Path_4102){0});
    __defaults_init_cxy_Path_4102((&(__t6)));
    Path_op__init_4107((&(__t6)), v3_spath);
    __ret = ((struct __cxy_un_string_strview_178_String_244_Path_4102){4, ((union __cxy_u_un_string_strview_178_String_244_Path_4102){._4 = __t6})});
    memset(&__t6, 0, sizeof(__t6));
    goto bb_1_exit;
bb_9_if_end: ;
    __ret = __copy___cxy_un_string_strview_178_String_244_Path_4102(&(path));
    goto bb_1_exit;
}

static struct __cxy_res_void mkdir_4141(struct __cxy_un_string_strview_178_String_244_Path_4102 path, uint16_t mode) {
    struct __cxy_res_void __ret = {0};
    struct cxy_Path_4102 v3_full = {0};
    struct cxy_strview_178 v4_spath = {0};
    int32_t v5_status = 0;
    struct __cxy_env_3 * __t0 = nullptr;
    struct cxy_IOError_2963 * __t1 = {0};
    struct cxy_String_244 * __t2 = {0};
    struct cxy_strview_178 __t3 = {0};
    struct cxy_strview_178 __t4 = {0};
    char * __t5 = nullptr;
    struct cxy_IOError_2963 * __t6 = {0};
    void * __t7 = nullptr;
    v3_full = expand_4132(__copy___cxy_un_string_strview_178_String_244_Path_4102(&(path)));
    v4_spath = Path_s_4117((&(v3_full)));
    __t0 = ((struct __cxy_env_3 *)__mm_alloc(&__ti___cxy_env_3, nullptr));
    (__t0)->mode = mode;
    v5_status = withNullTermination__i32_4134((&(v4_spath)), ((struct __cxy_cl_fn_p_char__i32){((void *)(__t0)), __cxy_closure_3, __cxy_closure_env_drop}));
    if ((v5_status) != (0)) goto bb_2_if_then; else goto bb_3_if_end;
bb_1_exit: ;
    __dtor_cxy_Path_4102(&v3_full);
    __dtor___cxy_un_string_strview_178_String_244_Path_4102(&path);
    return __ret;
bb_2_if_then: ;
    __t1 = ((struct cxy_IOError_2963 *)__mm_alloc(&__ti_cxy_IOError_2963, nullptr));
    (__t1)->__vptr = (&(g_vt_cxy_IOError_2963));
    (__t1)->name = "IOError";
    __t2 = ((struct cxy_String_244 *)__mm_alloc(&__ti_cxy_String_244, nullptr));
    (__t2)->__vptr = (&(g_vt_cxy_String_244));
    __t3 = ((struct cxy_strview_178){"creating directory ", 19ULL});
    OutputStream_op__lshift__strview_178_243(((struct cxy_OutputStream_233 *)(__t2)), (&(__t3)));
    OutputStream_op__lshift__strview_178_243(((struct cxy_OutputStream_233 *)(__t2)), (&(v4_spath)));
    __t4 = ((struct cxy_strview_178){" failed: ", 9ULL});
    OutputStream_op__lshift__strview_178_243(((struct cxy_OutputStream_233 *)(__t2)), (&(__t4)));
    __t5 = strerr_94();
    OutputStream_op__lshift__string_243(((struct cxy_OutputStream_233 *)(__t2)), (&(__t5)));
    (__t1)->msg = __t2;
    __t2 = nullptr;
    __t6 = __t1;
    __t1 = nullptr;
    __t7 = ((void *)(__t6));
    __t6 = nullptr;
    Exception_push_142(((struct cxy_Exception_137 *)(__t7)), "path", "", "mkdir", "stdlib/path.cxy", 423ULL);
    __ret = ((struct __cxy_res_void){1, ((union __cxy_u_res_void){._1 = __t7})});
    goto bb_1_exit;
bb_3_if_end: ;
    __ret = ((struct __cxy_res_void){0, ((union __cxy_u_res_void){._0 = 0})});
    goto bb_1_exit;
}

static bool __cxy_closure_1(void * __env, char * p) {
    bool __ret = 0;
    struct stat v3_s = {0};
    int32_t __t0 = 0;
    int32_t __t1 = 0;
    v3_s = ((struct stat){0});
    __t0 = stat_2969(((char *)(p)), (&(v3_s)));
    if ((__t0) != (0)) goto bb_2_if_then; else goto bb_3_if_end;
bb_1_exit: ;
    return __ret;
bb_2_if_then: ;
    __ret = false;
    goto bb_1_exit;
bb_3_if_end: ;
    if (((((v3_s).st_mode) & (61440))) == (32768)) goto bb_4_if_then; else goto bb_5_if_end;
bb_4_if_then: ;
    __ret = true;
    goto bb_1_exit;
bb_5_if_end: ;
    if (((((v3_s).st_mode) & (61440))) == (40960)) goto bb_6_if_then; else goto bb_7_if_end;
bb_6_if_then: ;
    __t1 = lstat_2971(((char *)(p)), (&(v3_s)));
    if ((__t1) != (0)) goto bb_8_if_then; else goto bb_9_if_end;
bb_7_if_end: ;
    __ret = false;
    goto bb_1_exit;
bb_8_if_then: ;
    __ret = false;
    goto bb_1_exit;
bb_9_if_end: ;
    __ret = (((((v3_s).st_mode) & (61440))) == (32768));
    goto bb_1_exit;
}

uint64_t Vector_elemSize__CharClass_3588_2912(struct cxy_Vector_2907__CharClass_3588 * this) {
    uint64_t __ret = 0;
    __ret = sizeof(struct cxy_CharClass_3588);
    return __ret;
}

void Vector_grow__CharClass_3588_2913(struct cxy_Vector_2907__CharClass_3588 * this) {
    uint64_t v1_newCap = 0;
    uint64_t __t0 = 0;
    uint64_t v3_es = 0;
    bool __t1 = 0;
    struct cxy_CharClass_3588 * v5_newData = nullptr;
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
    v3_es = Vector_elemSize__CharClass_3588_2912(this);
    if ((v3_es) == (0ULL)) goto bb_8_sc_short;
    __t1 = ((v1_newCap) <= (__cxy_udiv64(((~(0ULL))), (v3_es), "stdlib/vector.cxy", 33ULL)));
    goto bb_9_sc_merge;
bb_8_sc_short: ;
    __t1 = true;
bb_9_sc_merge: ;
    __cxy_assert(__t1, "stdlib/vector.cxy", 39ULL, 13ULL);
    __t2 = __realloc_buffer(((void *)((this)->_data)), ((v3_es) * (v1_newCap)));
    v5_newData = ((struct cxy_CharClass_3588 *)(__t2));
    if ((v3_es) > (0ULL)) goto bb_10_if_then; else goto bb_11_if_end;
bb_10_if_then: ;
    __cxy_assert(((v5_newData) != (nullptr)), "stdlib/vector.cxy", 42ULL, 17ULL);
bb_11_if_end: ;
    (this)->_data = v5_newData;
    (this)->_capacity = v1_newCap;
    goto bb_3_if_end;
}

void Vector_op__init__i32_2914(struct cxy_Vector_2907__i32 * this, uint64_t initialSize) {
    uint64_t v2_es = 0;
    bool __t0 = 0;
    void * __t1 = nullptr;
    (this)->_size = 0ULL;
    (this)->_capacity = initialSize;
    if (((this)->_capacity) > (0ULL)) goto bb_2_if_then; else goto bb_3_if_else;
bb_1_exit: ;
    return;
bb_2_if_then: ;
    v2_es = Vector_elemSize__i32_2912(this);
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
    (this)->_data = ((int32_t *)(__t1));
    if ((v2_es) > (0ULL)) goto bb_8_if_then; else goto bb_9_if_end;
bb_8_if_then: ;
    __cxy_assert((((this)->_data) != (nullptr)), "stdlib/vector.cxy", 62ULL, 17ULL);
bb_9_if_end: ;
    goto bb_4_if_end;
}

void Vector_push__OnePassFrame_3677_2917(struct cxy_Vector_2907__OnePassFrame_3677 * this, struct cxy_OnePassFrame_3677 item) {
    Vector_grow__OnePassFrame_3677_2913(this);
    ((this)->_data)[(this)->_size] = item;
    (((this)->_size)++);
    return;
}

bool Vector_empty__OnePassFrame_3677_2945(struct cxy_Vector_2907__OnePassFrame_3677 * this) {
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

void Vector_op__init__ClosureFrame_3626_2914(struct cxy_Vector_2907__ClosureFrame_3626 * this, uint64_t initialSize) {
    uint64_t v2_es = 0;
    bool __t0 = 0;
    void * __t1 = nullptr;
    (this)->_size = 0ULL;
    (this)->_capacity = initialSize;
    if (((this)->_capacity) > (0ULL)) goto bb_2_if_then; else goto bb_3_if_else;
bb_1_exit: ;
    return;
bb_2_if_then: ;
    v2_es = Vector_elemSize__ClosureFrame_3626_2912(this);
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
    (this)->_data = ((struct cxy_ClosureFrame_3626 *)(__t1));
    if ((v2_es) > (0ULL)) goto bb_8_if_then; else goto bb_9_if_end;
bb_8_if_then: ;
    __cxy_assert((((this)->_data) != (nullptr)), "stdlib/vector.cxy", 62ULL, 17ULL);
bb_9_if_end: ;
    goto bb_4_if_end;
}

static struct cxy_Path_4102 homedir_4131(void) {
    struct cxy_Path_4102 __ret = {0};
    struct cxy_strview_178 v1_dir = {0};
    struct __cxy_res_strview_178 __t0 = {0};
    struct cxy_strview_178 __t1 = {0};
    bool __t3 = 0;
    struct cxy_Path_4102 __t4 = {0};
    struct passwd v7_pw = {0};
    struct passwd * v8_res = nullptr;
    char v9_buf[1024] = {0};
    int32_t v10_rc = 0;
    uint32_t __t5 = 0;
    bool __t6 = 0;
    bool __t7 = 0;
    struct cxy_Path_4102 __t8 = {0};
    uint64_t v15_cap = 0;
    char * v16_heapBuf = nullptr;
    bool __t10 = 0;
    bool __t11 = 0;
    struct cxy_Path_4102 v20_out = {0};
    struct cxy_Path_4102 __t12 = {0};
    struct cxy_Path_4102 __t13 = {0};
    __t0 = getenv_2973("HOME", nullptr);
    if (((__t0).tag) == (0)) goto bb_2_catch_ok; else goto bb_3_catch_err;
bb_1_exit: ;
    __dtor___cxy_res_strview_178(&__t0);
    return __ret;
bb_2_catch_ok: ;
    __t1 = ((__t0).val)._0;
    (__t0).tag = 2;
    goto bb_4_catch_end;
bb_3_catch_err: ;
    __t1 = ((struct cxy_strview_178){"", 0ULL});
bb_4_catch_end: ;
    v1_dir = __t1;
    __t3 = strview_empty_206((&(v1_dir)));
    if (!(__t3)) goto bb_5_if_then; else goto bb_6_if_end;
bb_5_if_then: ;
    __t4 = ((struct cxy_Path_4102){0});
    __defaults_init_cxy_Path_4102((&(__t4)));
    Path_op__init_4107((&(__t4)), v1_dir);
    __ret = __t4;
    memset(&__t4, 0, sizeof(__t4));
    goto bb_1_exit;
bb_6_if_end: ;
    v7_pw = ((struct passwd){0});
    v8_res = nullptr;
    memset(v9_buf, 0, sizeof(v9_buf));
    __t5 = getuid();
    v10_rc = getpwuid_r(__t5, (&(v7_pw)), v9_buf, (sizeof(char) * 1024ULL), (&(v8_res)));
    if ((v10_rc) == (0)) goto bb_9_sc_rhs; else goto bb_10_sc_short;
bb_7_if_then: ;
    __t8 = ((struct cxy_Path_4102){0});
    __defaults_init_cxy_Path_4102((&(__t8)));
    Path_op__init_4105((&(__t8)), ((char *)((v8_res)->pw_dir)));
    __ret = __t8;
    memset(&__t8, 0, sizeof(__t8));
    goto bb_1_exit;
bb_8_if_end: ;
    if ((v10_rc) == (34)) goto bb_15_if_then; else goto bb_16_if_end;
bb_9_sc_rhs: ;
    __t7 = ((v8_res) != (nullptr));
    goto bb_11_sc_merge;
bb_10_sc_short: ;
    __t7 = false;
bb_11_sc_merge: ;
    if (__t7) goto bb_12_sc_rhs; else goto bb_13_sc_short;
bb_12_sc_rhs: ;
    __t6 = (((v8_res)->pw_dir) != (nullptr));
    goto bb_14_sc_merge;
bb_13_sc_short: ;
    __t6 = false;
bb_14_sc_merge: ;
    if (__t6) goto bb_7_if_then; else goto bb_8_if_end;
bb_15_if_then: ;
    v15_cap = 4096ULL;
    goto bb_17_while_cond;
bb_16_if_end: ;
    __t13 = ((struct cxy_Path_4102){0});
    __defaults_init_cxy_Path_4102((&(__t13)));
    Path_op__init_4104((&(__t13)));
    __ret = __t13;
    memset(&__t13, 0, sizeof(__t13));
    goto bb_1_exit;
bb_17_while_cond: ;
    if ((v15_cap) <= (65536ULL)) goto bb_18_while_body; else goto bb_19_while_end;
bb_18_while_body: ;
    v16_heapBuf = ((char *)(malloc(v15_cap)));
    if ((v16_heapBuf) == (nullptr)) goto bb_20_if_then; else goto bb_21_if_end;
bb_19_while_end: ;
    goto bb_16_if_end;
bb_20_if_then: ;
    goto bb_19_while_end;
bb_21_if_end: ;
    __t5 = getuid();
    v10_rc = getpwuid_r(__t5, (&(v7_pw)), v16_heapBuf, v15_cap, (&(v8_res)));
    if ((v10_rc) == (0)) goto bb_24_sc_rhs; else goto bb_25_sc_short;
bb_22_if_then: ;
    __t12 = ((struct cxy_Path_4102){0});
    __defaults_init_cxy_Path_4102((&(__t12)));
    Path_op__init_4105((&(__t12)), ((char *)((v8_res)->pw_dir)));
    v20_out = __t12;
    memset(&__t12, 0, sizeof(__t12));
    free(((void *)(v16_heapBuf)));
    __ret = v20_out;
    memset(&v20_out, 0, sizeof(v20_out));
    goto bb_1_exit;
bb_23_if_end: ;
    free(((void *)(v16_heapBuf)));
    if ((v10_rc) != (34)) goto bb_30_if_then; else goto bb_31_if_end;
bb_24_sc_rhs: ;
    __t11 = ((v8_res) != (nullptr));
    goto bb_26_sc_merge;
bb_25_sc_short: ;
    __t11 = false;
bb_26_sc_merge: ;
    if (__t11) goto bb_27_sc_rhs; else goto bb_28_sc_short;
bb_27_sc_rhs: ;
    __t10 = (((v8_res)->pw_dir) != (nullptr));
    goto bb_29_sc_merge;
bb_28_sc_short: ;
    __t10 = false;
bb_29_sc_merge: ;
    if (__t10) goto bb_22_if_then; else goto bb_23_if_end;
bb_30_if_then: ;
    goto bb_19_while_end;
bb_31_if_end: ;
    v15_cap = ((v15_cap) * (2));
    goto bb_17_while_cond;
}

static inline bool Path_op__truthy_4111(struct cxy_Path_4102 * this) {
    bool __ret = 0;
    bool __t0 = 0;
    __t0 = String_empty_300((this)->path);
    __ret = (!(__t0));
    return __ret;
}

static struct cxy_Path_4102 Path_op__div_4108(struct cxy_Path_4102 * this, struct cxy_strview_178 suffix) {
    struct cxy_Path_4102 __ret = {0};
    bool __t0 = 0;
    struct cxy_Path_4102 __t1 = {0};
    bool __t2 = 0;
    struct cxy_Path_4102 __t3 = {0};
    struct cxy_strview_178 __t4 = {0};
    struct cxy_String_244 * v8_res = {0};
    struct cxy_String_244 * __t5 = {0};
    struct cxy_strview_178 __t6 = {0};
    bool __t7 = 0;
    char * __t8 = nullptr;
    struct cxy_Path_4102 __t9 = {0};
    __t0 = Path_empty_4119(this);
    if (__t0) goto bb_2_if_then; else goto bb_3_if_end;
bb_1_exit: ;
    return __ret;
bb_2_if_then: ;
    __t1 = ((struct cxy_Path_4102){0});
    __defaults_init_cxy_Path_4102((&(__t1)));
    Path_op__init_4107((&(__t1)), suffix);
    __ret = __t1;
    memset(&__t1, 0, sizeof(__t1));
    goto bb_1_exit;
bb_3_if_end: ;
    __t2 = strview_empty_206((&(suffix)));
    if (__t2) goto bb_4_if_then; else goto bb_5_if_end;
bb_4_if_then: ;
    __t3 = ((struct cxy_Path_4102){0});
    __defaults_init_cxy_Path_4102((&(__t3)));
    __t4 = String_s_303((this)->path);
    Path_op__init_4107((&(__t3)), __t4);
    __ret = __t3;
    memset(&__t3, 0, sizeof(__t3));
    goto bb_1_exit;
bb_5_if_end: ;
    __t5 = ((struct cxy_String_244 *)__mm_alloc(&__ti_cxy_String_244, nullptr));
    (__t5)->__vptr = (&(g_vt_cxy_String_244));
    __t6 = String_s_303((this)->path);
    String_op__init_252(__t5, __t6);
    v8_res = __t5;
    __t5 = nullptr;
    __t7 = String_endswith_310(v8_res, "/");
    if (__t7) goto bb_6_if_then; else goto bb_7_if_else;
bb_6_if_then: ;
    OutputStream_op__lshift__strview_178_243(((struct cxy_OutputStream_233 *)(v8_res)), (&(suffix)));
    goto bb_8_if_end;
bb_7_if_else: ;
    __t8 = "/";
    OutputStream_op__lshift__strview_178_243(__mm_ref(OutputStream_op__lshift__string_243(((struct cxy_OutputStream_233 *)(v8_res)), (&(__t8))), "stdlib/path.cxy", 78ULL), (&(suffix)));
bb_8_if_end: ;
    __t9 = ((struct cxy_Path_4102){0});
    __defaults_init_cxy_Path_4102((&(__t9)));
    Path_op__init_4106((&(__t9)), v8_res);
    v8_res = nullptr;
    __ret = __t9;
    memset(&__t9, 0, sizeof(__t9));
    goto bb_1_exit;
}

static bool __cxy_closure_2(void * __env, char * p) {
    bool __ret = 0;
    int32_t __t0 = 0;
    __t0 = access(p, 0);
    __ret = ((__t0) == (0));
    return __ret;
}

void Path_op__init_4105(struct cxy_Path_4102 * this, char * s) {
    struct cxy_String_244 * __t0 = {0};
    struct cxy_String_244 * * __t1 = nullptr;
    struct cxy_String_244 * __t2 = {0};
    struct cxy_String_244 * __t3 = {0};
    __t0 = ((struct cxy_String_244 *)__mm_alloc(&__ti_cxy_String_244, nullptr));
    (__t0)->__vptr = (&(g_vt_cxy_String_244));
    String_op__init_250(__t0, s);
    __t1 = (&((this)->path));
    __t2 = __t0;
    __t0 = nullptr;
    __t3 = (*(__t1));
    (*(__t1)) = __t2;
    __t2 = nullptr;
    __smart_ptr_drop((sptr)__t3);
    return;
}

static int32_t __cxy_closure_3(void * __env, char * p) {
    struct __cxy_env_3 * __env_typed = nullptr;
    int32_t __ret = 0;
    int32_t __t0 = 0;
    __env_typed = ((struct __cxy_env_3 *)(__env));
    __t0 = mkdir(p, (__env_typed)->mode);
    __ret = __t0;
    return __ret;
}

uint64_t Vector_elemSize__CaptureThread_3623_2912(struct cxy_Vector_2907__CaptureThread_3623 * this) {
    uint64_t __ret = 0;
    __ret = sizeof(struct cxy_CaptureThread_3623);
    return __ret;
}

void Path_op__init_4106(struct cxy_Path_4102 * this, struct cxy_String_244 * s) {
    struct cxy_String_244 * * __t0 = nullptr;
    struct cxy_String_244 * __t1 = {0};
    struct cxy_String_244 * __t2 = {0};
    __t0 = (&((this)->path));
    __t1 = s;
    s = nullptr;
    __t2 = (*(__t0));
    (*(__t0)) = __t1;
    __t1 = nullptr;
    __smart_ptr_drop((sptr)__t2);
    return;
}

static inline void Path_op__init_4104(struct cxy_Path_4102 * this) {
    return;
}

static inline bool Path_empty_4119(struct cxy_Path_4102 * this) {
    bool __ret = 0;
    bool __t0 = 0;
    __t0 = String_empty_300((this)->path);
    __ret = __t0;
    return __ret;
}

int64_t Atomic_load__i64_3229(struct cxy_Atomic_3225__i64 * this, cxy_MemoryOrder_3218 order) {
    int64_t __ret = 0;
    bool __t0 = 0;
    int32_t v4_ord = 0;
    int64_t __t1 = 0;
    if ((order) != (3)) goto bb_2_sc_rhs; else goto bb_3_sc_short;
bb_1_exit: ;
    return __ret;
bb_2_sc_rhs: ;
    __t0 = ((order) != (4));
    goto bb_4_sc_merge;
bb_3_sc_short: ;
    __t0 = false;
bb_4_sc_merge: ;
    __cxy_assert(__t0, "stdlib/atomic.cxy", 64ULL, 9ULL);
    v4_ord = casFailureOrder_3224(order);
    __t1 = __atomic_load_n((&((this)->_value)), v4_ord);
    __ret = __t1;
    goto bb_1_exit;
}

#if defined(__clang__)
#pragma clang diagnostic pop
#elif defined(__GNUC__)
#pragma GCC diagnostic pop
#else
#error "Unsupported compiler"
#endif

