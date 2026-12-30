#include "common.h"
static struct cxy_String_244 * normalizePath_3880(struct cxy_strview_178 raw);
static void Vector_push__strview_178_2917(struct cxy_Vector_2907__strview_178 * this, struct cxy_strview_178 item);
static void __cxy_init_g_27(void);

void __defaults_init_cxy_String_244(struct cxy_String_244 * this) {
    (this)->_capacity = 0ULL;
    (this)->_size = 0ULL;
    (this)->_data = nullptr;
    return;
}

void String_op__init_250(struct cxy_String_244 * this, char * str) {
    OutputStream_appendString_235(((struct cxy_OutputStream_233 *)(this)), str);
    return;
}

struct cxy_OutputStream_233 * OutputStream_op__lshift__char_243(struct cxy_OutputStream_233 * this, char * val) {
    struct cxy_OutputStream_233 * __ret = nullptr;
    char * v3_byte = nullptr;
    v3_byte = val;
    ((((struct cxy_OutputStream_233 *)(this)))->__vptr)->append(((void *)(this)), ((void *)(((char *)(v3_byte)))), 1);
    __ret = this;
    return __ret;
}

void __dtor_cxy_Regex_3681(void * obj) {
    struct cxy_Regex_3681 * self = nullptr;
    self = ((struct cxy_Regex_3681 *)(obj));
    Regex_op__deinit_3697(self);
    __smart_ptr_drop(((void *)((self)->_pattern)));
    __smart_ptr_drop(((void *)((self)->_insts)));
    __smart_ptr_drop(((void *)((self)->_classes)));
    __smart_ptr_drop(((void *)((self)->_groupNames)));
    return;
}

char * Exception_what_141(struct cxy_Exception_137 * this) {
    char * __ret = nullptr;
    __ret = (this)->name;
    return __ret;
}

bool isnull__String_244_232(struct cxy_String_244 * cls) {
    bool __ret = 0;
    __ret = ((cls) == (nullptr));
    return __ret;
}

void __dtor_cxy_FileDescriptor_2985(struct cxy_FileDescriptor_2985 * obj) {
    struct cxy_FileDescriptor_2985 * self = nullptr;
    self = obj;
    FileDescriptor_op__deinit_2990(self);
    return;
}

bool strview_op__neq_189(struct cxy_strview_178 * this, struct cxy_strview_178 * other) {
    bool __ret = 0;
    bool __t0 = 0;
    int32_t __t1 = 0;
    if (((this)->_size) != ((other)->_size)) goto bb_3_sc_short; else goto bb_2_sc_rhs;
bb_1_exit: ;
    return __ret;
bb_2_sc_rhs: ;
    __t1 = strview_compare_187(this, other);
    __t0 = ((__t1) != (0));
    goto bb_4_sc_merge;
bb_3_sc_short: ;
    __t0 = true;
bb_4_sc_merge: ;
    __ret = __t0;
    goto bb_1_exit;
}

void __dtor_cxy_Vector_2907__bool(void * obj) {
    struct cxy_Vector_2907__bool * self = nullptr;
    self = ((struct cxy_Vector_2907__bool *)(obj));
    Vector_op__deinit__bool_2916(self);
    return;
}

void __dtor___cxy_cl_fn_p_char__i32(struct __cxy_cl_fn_p_char__i32 * self) {
    if (((self)->dtor) != (nullptr)) goto bb_1_if_then; else goto bb_2_exit;
bb_1_if_then: ;
    (self)->dtor((self)->env);
    (self)->env = nullptr;
    (self)->dtor = nullptr;
bb_2_exit: ;
    return;
}

struct __cxy_cl_fn_p_char__i32 __copy___cxy_cl_fn_p_char__i32(struct __cxy_cl_fn_p_char__i32 * src) {
    if (((src)->dtor) != (nullptr)) goto bb_1_if_then; else goto bb_3_exit;
bb_1_if_then: ;
    if (((src)->env) != (nullptr)) goto bb_2_if_then; else goto bb_3_exit;
bb_2_if_then: ;
    __smart_ptr_get((src)->env);
bb_3_exit: ;
    return (*(src));
}

struct __cxy_opt_u64 strview_rIndexOf_219(struct cxy_strview_178 * this, char ch) {
    struct __cxy_opt_u64 __ret = {0};
    uint64_t v3_i = 0;
    v3_i = (this)->_size;
    goto bb_2_while_cond;
bb_1_exit: ;
    return __ret;
bb_2_while_cond: ;
    if ((v3_i) > (0ULL)) goto bb_3_while_body; else goto bb_4_while_end;
bb_3_while_body: ;
    ((v3_i)--);
    if ((((this)->s)[v3_i]) == (ch)) goto bb_5_if_then; else goto bb_6_if_end;
bb_4_while_end: ;
    __ret = ((struct __cxy_opt_u64){0});
    goto bb_1_exit;
bb_5_if_then: ;
    __ret = ((struct __cxy_opt_u64){1, v3_i});
    goto bb_1_exit;
bb_6_if_end: ;
    goto bb_2_while_cond;
}

static void __cxy_init_g_27(void) {
    g_ONE_PASS_MATCH_BIT_3676 = ((uint64_t)((uint64_t)(1ULL) << ((uint32_t)(63ULL) & 63U)));
}

void __cxy_init_g_30(void) {
    g_stackSize_3098 = stackAlign_3096(((1024ULL) * (1024ULL)), g_SysConfPageSize_371);
    return;
}

struct cxy_String_244 * joinPath_3882(struct cxy_strview_178 base, struct cxy_strview_178 rel) {
    struct cxy_String_244 * __ret = {0};
    bool __t0 = 0;
    uint64_t __t1 = 0;
    struct cxy_String_244 * __t2 = {0};
    bool __t3 = 0;
    bool __t4 = 0;
    struct cxy_strview_178 __t5 = {0};
    struct cxy_String_244 * v10_joined = {0};
    uint32_t __t9 = 0;
    bool __drop_0 = 0;
    __drop_0 = false;
    __t1 = strview_size_203((&(rel)));
    if ((__t1) > (0ULL)) goto bb_4_sc_rhs; else goto bb_5_sc_short;
bb_1_exit: ;
    if (__drop_0) {
        __smart_ptr_drop((sptr)v10_joined);
    }
    __drop_0 = false;
    return __ret;
bb_2_if_then: ;
    __t2 = normalizePath_3880(rel);
    __ret = __t2;
    __t2 = nullptr;
    goto bb_1_exit;
bb_3_if_end: ;
    __t4 = strview_empty_206((&(base)));
    if (__t4) goto bb_10_sc_short; else goto bb_9_sc_rhs;
bb_4_sc_rhs: ;
    __t0 = (((unsigned char)(strview_op__idx_200((&(rel)), 0))) == (47));
    goto bb_6_sc_merge;
bb_5_sc_short: ;
    __t0 = false;
bb_6_sc_merge: ;
    if (__t0) goto bb_2_if_then; else goto bb_3_if_end;
bb_7_if_then: ;
    __t2 = normalizePath_3880(rel);
    __ret = __t2;
    __t2 = nullptr;
    goto bb_1_exit;
bb_8_if_end: ;
    __t2 = ((struct cxy_String_244 *)__mm_alloc(&__ti_cxy_String_244, nullptr));
    (__t2)->__vptr = (&(g_vt_cxy_String_244));
    String_op__init_252(__t2, base);
    v10_joined = __t2;
    __t2 = nullptr;
    __drop_0 = true;
    __t1 = strview_size_203((&(base)));
    if (((unsigned char)(strview_op__idx_200((&(base)), ((__t1) - (1ULL))))) != (47)) goto bb_12_if_then; else goto bb_13_if_end;
bb_9_sc_rhs: ;
    __t5 = ((struct cxy_strview_178){".", 1ULL});
    __t3 = strview_op__eq_188((&(base)), (&(__t5)));
    goto bb_11_sc_merge;
bb_10_sc_short: ;
    __t3 = true;
bb_11_sc_merge: ;
    if (__t3) goto bb_7_if_then; else goto bb_8_if_end;
bb_12_if_then: ;
    __t9 = 47;
    OutputStream_op__lshift__wchar_243(((struct cxy_OutputStream_233 *)(v10_joined)), (&(__t9)));
bb_13_if_end: ;
    OutputStream_op__lshift__strview_178_243(((struct cxy_OutputStream_233 *)(v10_joined)), (&(rel)));
    __t5 = String_view_304(v10_joined);
    __t2 = normalizePath_3880(__t5);
    __ret = __t2;
    __t2 = nullptr;
    goto bb_1_exit;
}

struct cxy_String_244 * Vector_op__idx__String_244_2923(struct cxy_Vector_2907__String_244 * this, int32_t index) {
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
    __cxy_check(__t0, "stdlib/vector.cxy", 176ULL, 9ULL);
    __ret = ((this)->_data)[index];
    goto bb_1_exit;
}

static struct cxy_String_244 * normalizePath_3880(struct cxy_strview_178 raw) {
    struct cxy_String_244 * __ret = {0};
    bool v2_isAbs = 0;
    bool __t0 = 0;
    uint64_t __t1 = 0;
    struct cxy_Vector_2907__strview_178 * v5_parts = {0};
    struct cxy_Vector_2907__strview_178 * __t2 = {0};
    uint64_t v7_pos = 0;
    bool __t4 = 0;
    uint64_t v12_end = 0;
    bool __t7 = 0;
    struct cxy_strview_178 v15_seg = {0};
    struct cxy_strview_178 __t9 = {0};
    bool __t11 = 0;
    bool __t12 = 0;
    struct cxy_String_244 * v22_out = {0};
    struct cxy_String_244 * __t15 = {0};
    uint32_t __t16 = 0;
    uint64_t v25_i = 0;
    char * __t20 = nullptr;
    __t1 = strview_size_203((&(raw)));
    if ((__t1) > (0ULL)) goto bb_2_sc_rhs; else goto bb_3_sc_short;
bb_1_exit: ;
    __smart_ptr_drop((sptr)v5_parts);
    return __ret;
bb_2_sc_rhs: ;
    __t0 = (((unsigned char)(strview_op__idx_200((&(raw)), 0))) == (47));
    goto bb_4_sc_merge;
bb_3_sc_short: ;
    __t0 = false;
bb_4_sc_merge: ;
    v2_isAbs = __t0;
    __t2 = ((struct cxy_Vector_2907__strview_178 *)__mm_alloc(&__ti_cxy_Vector_2907__strview_178, nullptr));
    (__t2)->__vptr = (&(g_vt_cxy_Vector_2907__strview_178));
    Vector_op__init__strview_178_2914(__t2, ((uint64_t)(16)));
    v5_parts = __t2;
    __t2 = nullptr;
    v7_pos = 0ULL;
bb_5_while_cond: ;
    __t1 = strview_size_203((&(raw)));
    if ((v7_pos) < (__t1)) goto bb_6_while_body; else goto bb_7_while_end;
bb_6_while_body: ;
    goto bb_8_while_cond;
bb_7_while_end: ;
    __t15 = ((struct cxy_String_244 *)__mm_alloc(&__ti_cxy_String_244, nullptr));
    (__t15)->__vptr = (&(g_vt_cxy_String_244));
    String_op__init_249(__t15);
    v22_out = __t15;
    __t15 = nullptr;
    if (v2_isAbs) goto bb_34_if_then; else goto bb_35_if_end;
bb_8_while_cond: ;
    __t1 = strview_size_203((&(raw)));
    if ((v7_pos) < (__t1)) goto bb_11_sc_rhs; else goto bb_12_sc_short;
bb_9_while_body: ;
    v7_pos = ((v7_pos) + (1));
    goto bb_8_while_cond;
bb_10_while_end: ;
    __t1 = strview_size_203((&(raw)));
    if ((v7_pos) >= (__t1)) goto bb_14_if_then; else goto bb_15_if_end;
bb_11_sc_rhs: ;
    __t4 = (((unsigned char)(strview_op__idx_200((&(raw)), v7_pos))) == (47));
    goto bb_13_sc_merge;
bb_12_sc_short: ;
    __t4 = false;
bb_13_sc_merge: ;
    if (__t4) goto bb_9_while_body; else goto bb_10_while_end;
bb_14_if_then: ;
    goto bb_7_while_end;
bb_15_if_end: ;
    v12_end = v7_pos;
bb_16_while_cond: ;
    __t1 = strview_size_203((&(raw)));
    if ((v12_end) < (__t1)) goto bb_19_sc_rhs; else goto bb_20_sc_short;
bb_17_while_body: ;
    v12_end = ((v12_end) + (1));
    goto bb_16_while_cond;
bb_18_while_end: ;
    v15_seg = strview_substr_208((&(raw)), v7_pos, ((int64_t)(((v12_end) - (v7_pos)))));
    v7_pos = v12_end;
    __t9 = ((struct cxy_strview_178){".", 1ULL});
    if (strview_op__eq_188((&(v15_seg)), (&(__t9)))) goto bb_22_if_then; else goto bb_23_if_end;
bb_19_sc_rhs: ;
    __t7 = (((unsigned char)(strview_op__idx_200((&(raw)), v12_end))) != (47));
    goto bb_21_sc_merge;
bb_20_sc_short: ;
    __t7 = false;
bb_21_sc_merge: ;
    if (__t7) goto bb_17_while_body; else goto bb_18_while_end;
bb_22_if_then: ;
    goto bb_5_while_cond;
bb_23_if_end: ;
    __t9 = ((struct cxy_strview_178){"..", 2ULL});
    if (strview_op__eq_188((&(v15_seg)), (&(__t9)))) goto bb_24_if_then; else goto bb_25_if_end;
bb_24_if_then: ;
    __t12 = Vector_empty__strview_178_2945(v5_parts);
    if (!(__t12)) goto bb_29_sc_rhs; else goto bb_30_sc_short;
bb_25_if_end: ;
    Vector_push__strview_178_2917(v5_parts, v15_seg);
    goto bb_5_while_cond;
bb_26_if_then: ;
    Vector_pop__strview_178_2919(v5_parts);
    goto bb_28_if_end;
bb_27_if_else: ;
    if (!(v2_isAbs)) goto bb_32_if_then; else goto bb_33_if_end;
bb_28_if_end: ;
    goto bb_5_while_cond;
bb_29_sc_rhs: ;
    __t1 = Vector_size__strview_178_2944(v5_parts);
    __t9 = ((struct cxy_strview_178){"..", 2ULL});
    __t11 = strview_op__neq_189(Vector_op__idx__strview_178_2923(v5_parts, ((int32_t)(((__t1) - (1ULL))))), (&(__t9)));
    goto bb_31_sc_merge;
bb_30_sc_short: ;
    __t11 = false;
bb_31_sc_merge: ;
    if (__t11) goto bb_26_if_then; else goto bb_27_if_else;
bb_32_if_then: ;
    Vector_push__strview_178_2917(v5_parts, v15_seg);
bb_33_if_end: ;
    goto bb_28_if_end;
bb_34_if_then: ;
    __t16 = 47;
    OutputStream_op__lshift__wchar_243(((struct cxy_OutputStream_233 *)(v22_out)), (&(__t16)));
bb_35_if_end: ;
    v25_i = 0ULL;
bb_36_while_cond: ;
    __t1 = Vector_size__strview_178_2944(v5_parts);
    if ((v25_i) < (__t1)) goto bb_37_while_body; else goto bb_38_while_end;
bb_37_while_body: ;
    if ((v25_i) > (0ULL)) goto bb_39_if_then; else goto bb_40_if_end;
bb_38_while_end: ;
    __t12 = String_empty_300(v22_out);
    if (__t12) goto bb_41_if_then; else goto bb_42_if_end;
bb_39_if_then: ;
    __t16 = 47;
    OutputStream_op__lshift__wchar_243(((struct cxy_OutputStream_233 *)(v22_out)), (&(__t16)));
bb_40_if_end: ;
    OutputStream_op__lshift__strview_178_243(((struct cxy_OutputStream_233 *)(v22_out)), Vector_op__idx__strview_178_2923(v5_parts, ((int32_t)(v25_i))));
    v25_i = ((v25_i) + (1));
    goto bb_36_while_cond;
bb_41_if_then: ;
    if (v2_isAbs) goto bb_43_tern_then; else goto bb_44_tern_else;
bb_42_if_end: ;
    __ret = v22_out;
    v22_out = nullptr;
    goto bb_1_exit;
bb_43_tern_then: ;
    __t20 = "/";
    goto bb_45_tern_merge;
bb_44_tern_else: ;
    __t20 = ".";
bb_45_tern_merge: ;
    OutputStream_op__lshift__string_243(((struct cxy_OutputStream_233 *)(v22_out)), (&(__t20)));
    goto bb_42_if_end;
}

static void Vector_push__strview_178_2917(struct cxy_Vector_2907__strview_178 * this, struct cxy_strview_178 item) {
    Vector_grow__strview_178_2913(this);
    ((this)->_data)[(this)->_size] = item;
    (((this)->_size)++);
    return;
}

void Vector_clear__u32_2915(struct cxy_Vector_2907__u32 * this) {
    (this)->_size = 0ULL;
    return;
}

uint64_t Vector_elemSize__Span_3592_2912(struct cxy_Vector_2907__Span_3592 * this) {
    uint64_t __ret = 0;
    __ret = sizeof(struct cxy_Span_3592);
    return __ret;
}

uint64_t Vector_size__i32_2944(struct cxy_Vector_2907__i32 * this) {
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

struct cxy_OnePassFrame_3677 Vector_pop__OnePassFrame_3677_2919(struct cxy_Vector_2907__OnePassFrame_3677 * this) {
    struct cxy_OnePassFrame_3677 __ret = {0};
    struct cxy_OnePassFrame_3677 v2_item = {0};
    __cxy_assert((((this)->_size) > (0ULL)), "stdlib/vector.cxy", 105ULL, 9ULL);
    (((this)->_size)--);
    v2_item = ((this)->_data)[(this)->_size];
    __ret = v2_item;
    return __ret;
}

uint32_t Vector_op__idx__u32_2923(struct cxy_Vector_2907__u32 * this, int32_t index) {
    uint32_t __ret = 0;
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

void Vector_push__BoundsThread_3620_2917(struct cxy_Vector_2907__BoundsThread_3620 * this, struct cxy_BoundsThread_3620 item) {
    Vector_grow__BoundsThread_3620_2913(this);
    ((this)->_data)[(this)->_size] = item;
    (((this)->_size)++);
    return;
}

uint64_t Vector_elemSize__bool_2912(struct cxy_Vector_2907__bool * this) {
    uint64_t __ret = 0;
    __ret = sizeof(bool);
    return __ret;
}

void Vector_grow__bool_2913(struct cxy_Vector_2907__bool * this) {
    uint64_t v1_newCap = 0;
    uint64_t __t0 = 0;
    uint64_t v3_es = 0;
    bool __t1 = 0;
    bool * v5_newData = nullptr;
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
    v3_es = Vector_elemSize__bool_2912(this);
    if ((v3_es) == (0ULL)) goto bb_8_sc_short;
    __t1 = ((v1_newCap) <= (__cxy_udiv64(((~(0ULL))), (v3_es), "stdlib/vector.cxy", 33ULL)));
    goto bb_9_sc_merge;
bb_8_sc_short: ;
    __t1 = true;
bb_9_sc_merge: ;
    __cxy_assert(__t1, "stdlib/vector.cxy", 39ULL, 13ULL);
    __t2 = __realloc_buffer(((void *)((this)->_data)), ((v3_es) * (v1_newCap)));
    v5_newData = ((bool *)(__t2));
    if ((v3_es) > (0ULL)) goto bb_10_if_then; else goto bb_11_if_end;
bb_10_if_then: ;
    __cxy_assert(((v5_newData) != (nullptr)), "stdlib/vector.cxy", 42ULL, 17ULL);
bb_11_if_end: ;
    (this)->_data = v5_newData;
    (this)->_capacity = v1_newCap;
    goto bb_3_if_end;
}

uint64_t Vector_elemSize__i32_2912(struct cxy_Vector_2907__i32 * this) {
    uint64_t __ret = 0;
    __ret = sizeof(int32_t);
    return __ret;
}

#if defined(__clang__)
#pragma clang diagnostic pop
#elif defined(__GNUC__)
#pragma GCC diagnostic pop
#else
#error "Unsupported compiler"
#endif

