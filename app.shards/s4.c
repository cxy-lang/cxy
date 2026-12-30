#include "common.h"
static struct __cxy_res_FileDescriptor_2985 open_2993(struct __cxy_un_string_strview_178_String_244 path, bool nonBlocking, int32_t flags, int32_t mode);
static struct __cxy_opt_u64 FileInputStream_seek_3019(struct cxy_FileInputStream_3012 * this, uint64_t off, cxy_Seek_2981 whence);
static void FileInputStream_op__init_3015(struct cxy_FileInputStream_3012 * this, int32_t fd, bool closeOnDestruct, bool nonBlocking);
static struct __cxy_res_String_244 FileInputStream_readAsync_3022(struct cxy_FileInputStream_3012 * this, uint64_t timeout);
static struct __cxy_res_String_244 FileInputStream_readAll_3023(struct cxy_FileInputStream_3012 * this);
static void FileDescriptor_close_2989(struct cxy_FileDescriptor_2985 * this);
static bool setNonblocking_2972(int32_t fd, bool blocking);
static void FileDescriptor_op__init_2988(struct cxy_FileDescriptor_2985 * this, int32_t fd, bool closeAfter);
static struct __cxy_res_void FileInputStream_readAsync_3020(struct cxy_FileInputStream_3012 * this, struct cxy_OutputStream_233 * os, uint64_t timeout);
static struct __cxy_res_void FileInputStream_readAll_3024(struct cxy_FileInputStream_3012 * this, struct cxy_OutputStream_233 * os);
static char * waitErrorReason_3007(int32_t ret);
static void Vector_clear__bool_2915(struct cxy_Vector_2907__bool * this);
static void __cxy_init_g_25(void);

void String_op__init_252(struct cxy_String_244 * this, struct cxy_strview_178 str) {
    OutputStream_appendString_236(((struct cxy_OutputStream_233 *)(this)), (&(str)));
    return;
}

bool strview_empty_206(struct cxy_strview_178 * this) {
    bool __ret = 0;
    __ret = (((this)->_size) == (0ULL));
    return __ret;
}

void __dtor_cxy_TraceRunResult_4(struct cxy_TraceRunResult_4 * obj) {
    struct cxy_TraceRunResult_4 * self = nullptr;
    self = obj;
    __smart_ptr_drop(((void *)((self)->output)));
    return;
}

struct cxy_TraceRunResult_4 __copy_cxy_TraceRunResult_4(struct cxy_TraceRunResult_4 * src) {
    struct cxy_TraceRunResult_4 res = {0};
    res = (*(src));
    (res).output = ((struct cxy_String_244 *)__smart_ptr_get((sptr)((src)->output)));
    return res;
}

struct cxy_OutputStream_233 * OutputStream_op__lshift__i32_243(struct cxy_OutputStream_233 * this, int32_t * val) {
    struct cxy_OutputStream_233 * __ret = nullptr;
    OutputStream_appendSignedInt_237(this, ((int128_t)((*(val)))));
    __ret = this;
    return __ret;
}

void strview_op__init_183(struct cxy_strview_178 * this, char * s, uint64_t size) {
    (this)->s = s;
    (this)->_size = size;
    return;
}

void OutputStream_appendString_236(struct cxy_OutputStream_233 * this, struct cxy_strview_178 * s) {
    uint64_t __t0 = 0;
    __t0 = strview_size_203(s);
    ((((struct cxy_OutputStream_233 *)(this)))->__vptr)->append(((void *)(this)), ((void *)((s)->s)), __t0);
    return;
}

int32_t strview_compare_187(struct cxy_strview_178 * this, struct cxy_strview_178 * other) {
    int32_t __ret = 0;
    uint64_t v3_common = 0;
    int32_t v4_order = 0;
    v3_common = (this)->_size;
    if (((other)->_size) < (v3_common)) goto bb_2_if_then; else goto bb_3_if_end;
bb_1_exit: ;
    return __ret;
bb_2_if_then: ;
    v3_common = (other)->_size;
bb_3_if_end: ;
    if ((v3_common) > (0ULL)) goto bb_4_if_then; else goto bb_5_if_end;
bb_4_if_then: ;
    v4_order = memcmp(((void *)((this)->s)), ((void *)((other)->s)), v3_common);
    if ((v4_order) != (0)) goto bb_6_if_then; else goto bb_7_if_end;
bb_5_if_end: ;
    if (((this)->_size) == ((other)->_size)) goto bb_8_if_then; else goto bb_9_if_else;
bb_6_if_then: ;
    __ret = v4_order;
    goto bb_1_exit;
bb_7_if_end: ;
    goto bb_5_if_end;
bb_8_if_then: ;
    __ret = 0;
    goto bb_1_exit;
bb_9_if_else: ;
    if (((this)->_size) < ((other)->_size)) goto bb_11_if_then; else goto bb_12_if_else;
bb_10_if_end: ;
    goto bb_1_exit;
bb_11_if_then: ;
    __ret = (-(1));
    goto bb_1_exit;
bb_12_if_else: ;
    __ret = 1;
    goto bb_1_exit;
    goto bb_10_if_end;
}

void __dtor___cxy_un_string_strview_178_String_244_Path_4102(struct __cxy_un_string_strview_178_String_244_Path_4102 * self) {
    switch ((self)->tag) {
        case 3: goto bb_2_ud;
        case 4: goto bb_3_ud;
        default: goto bb_1_exit;
    }
bb_1_exit: ;
    return;
bb_2_ud: ;
    __smart_ptr_drop(((void *)(((self)->val)._3)));
    (self)->tag = 0;
    goto bb_1_exit;
bb_3_ud: ;
    __dtor_cxy_Path_4102((&(((self)->val)._4)));
    (self)->tag = 0;
    goto bb_1_exit;
}

struct __cxy_un_string_strview_178_String_244_Path_4102 __copy___cxy_un_string_strview_178_String_244_Path_4102(struct __cxy_un_string_strview_178_String_244_Path_4102 * src) {
    struct __cxy_un_string_strview_178_String_244_Path_4102 res = {0};
    res = (*(src));
    switch ((src)->tag) {
        case 2: goto bb_2_uc;
        case 3: goto bb_3_uc;
        case 4: goto bb_4_uc;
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
bb_4_uc: ;
    ((res).val)._4 = __copy_cxy_Path_4102((&(((src)->val)._4)));
    goto bb_1_exit;
}

void __dtor_cxy_OSError_2966(void * obj) {
    struct cxy_OSError_2966 * self = nullptr;
    self = ((struct cxy_OSError_2966 *)(obj));
    __dtor_cxy_Exception_137(((void *)(self)));
    __smart_ptr_drop(((void *)((self)->msg)));
    return;
}

void __dtor___cxy_cl_fn_p_void_u8_u8_i32_i32__i32(struct __cxy_cl_fn_p_void_u8_u8_i32_i32__i32 * self) {
    if (((self)->dtor) != (nullptr)) goto bb_1_if_then; else goto bb_2_exit;
bb_1_if_then: ;
    (self)->dtor((self)->env);
    (self)->env = nullptr;
    (self)->dtor = nullptr;
bb_2_exit: ;
    return;
}

struct __cxy_cl_fn_p_void_u8_u8_i32_i32__i32 __copy___cxy_cl_fn_p_void_u8_u8_i32_i32__i32(struct __cxy_cl_fn_p_void_u8_u8_i32_i32__i32 * src) {
    if (((src)->dtor) != (nullptr)) goto bb_1_if_then; else goto bb_3_exit;
bb_1_if_then: ;
    if (((src)->env) != (nullptr)) goto bb_2_if_then; else goto bb_3_exit;
bb_2_if_then: ;
    __smart_ptr_get((src)->env);
bb_3_exit: ;
    return (*(src));
}

void __dtor_cxy_Vector_2907__u32(void * obj) {
    struct cxy_Vector_2907__u32 * self = nullptr;
    self = ((struct cxy_Vector_2907__u32 *)(obj));
    Vector_op__deinit__u32_2916(self);
    return;
}

struct __cxy_opt_u64 __vt_thunk_FileInputStream_seek_3019_261(void * __p0, uint64_t __p1, cxy_Seek_2981 __p2) {
    return ((struct __cxy_opt_u64)(FileInputStream_seek_3019(__p0, __p1, __p2)));
}

void __dtor___cxy_cl_fn_p_char__bool(struct __cxy_cl_fn_p_char__bool * self) {
    if (((self)->dtor) != (nullptr)) goto bb_1_if_then; else goto bb_2_exit;
bb_1_if_then: ;
    (self)->dtor((self)->env);
    (self)->env = nullptr;
    (self)->dtor = nullptr;
bb_2_exit: ;
    return;
}

struct __cxy_cl_fn_p_char__bool __copy___cxy_cl_fn_p_char__bool(struct __cxy_cl_fn_p_char__bool * src) {
    if (((src)->dtor) != (nullptr)) goto bb_1_if_then; else goto bb_3_exit;
bb_1_if_then: ;
    if (((src)->env) != (nullptr)) goto bb_2_if_then; else goto bb_3_exit;
bb_2_if_then: ;
    __smart_ptr_get((src)->env);
bb_3_exit: ;
    return (*(src));
}

bool String_endswith_310(struct cxy_String_244 * this, char * suffix) {
    bool __ret = 0;
    struct cxy_strview_178 __t0 = {0};
    char * __t1 = nullptr;
    uint64_t __t2 = 0;
    bool __t3 = 0;
    __t0 = String_view_304(this);
    __t1 = suffix;
    if ((__t1) != (nullptr)) goto bb_2_sv_nn; else goto bb_3_sv_null;
bb_1_exit: ;
    return __ret;
bb_2_sv_nn: ;
    __t2 = strlen(__t1);
    goto bb_4_sv_end;
bb_3_sv_null: ;
    __t2 = 0ULL;
bb_4_sv_end: ;
    __t3 = strview_endswith_220((&(__t0)), ((struct cxy_strview_178){__t1, __t2}));
    __ret = __t3;
    goto bb_1_exit;
}

static void __cxy_init_g_25(void) {
    g_IFLAG_DOT_ALL_3573 = 2ULL;
}

void Vector_op__deinit__String_244_2916(struct cxy_Vector_2907__String_244 * this) {
    Vector_clear__String_244_2915(this);
    if (((this)->_data) != (nullptr)) goto bb_2_if_then; else goto bb_3_if_end;
bb_1_exit: ;
    return;
bb_2_if_then: ;
    __free_buffer(((void *)((this)->_data)));
    (this)->_data = nullptr;
bb_3_if_end: ;
    goto bb_1_exit;
}

void Vector_op__deinit__TraceEnvPair_1_2916(struct cxy_Vector_2907__TraceEnvPair_1 * this) {
    Vector_clear__TraceEnvPair_1_2915(this);
    if (((this)->_data) != (nullptr)) goto bb_2_if_then; else goto bb_3_if_end;
bb_1_exit: ;
    return;
bb_2_if_then: ;
    __free_buffer(((void *)((this)->_data)));
    (this)->_data = nullptr;
bb_3_if_end: ;
    goto bb_1_exit;
}

struct __cxy_res_void setenv_2974(char * name, char * value, bool overwrite) {
    struct __cxy_res_void __ret = {0};
    int32_t __t0 = 0;
    struct cxy_OSError_2966 * __t1 = {0};
    struct cxy_String_244 * __t2 = {0};
    struct cxy_strview_178 __t3 = {0};
    struct cxy_strview_178 __t4 = {0};
    struct cxy_strview_178 __t5 = {0};
    char * __t6 = nullptr;
    struct cxy_OSError_2966 * __t7 = {0};
    void * __t8 = nullptr;
    __t0 = setenv(((char *)(name)), ((char *)(value)), ((uint8_t)(overwrite)));
    if ((__t0) != (0)) goto bb_2_if_then; else goto bb_3_if_end;
bb_1_exit: ;
    return __ret;
bb_2_if_then: ;
    __t1 = ((struct cxy_OSError_2966 *)__mm_alloc(&__ti_cxy_OSError_2966, nullptr));
    (__t1)->__vptr = (&(g_vt_cxy_OSError_2966));
    (__t1)->name = "OSError";
    __t2 = ((struct cxy_String_244 *)__mm_alloc(&__ti_cxy_String_244, nullptr));
    (__t2)->__vptr = (&(g_vt_cxy_String_244));
    __t3 = ((struct cxy_strview_178){"setenv ", 7ULL});
    OutputStream_op__lshift__strview_178_243(((struct cxy_OutputStream_233 *)(__t2)), (&(__t3)));
    OutputStream_op__lshift__string_243(((struct cxy_OutputStream_233 *)(__t2)), (&(name)));
    __t4 = ((struct cxy_strview_178){"=", 1ULL});
    OutputStream_op__lshift__strview_178_243(((struct cxy_OutputStream_233 *)(__t2)), (&(__t4)));
    OutputStream_op__lshift__string_243(((struct cxy_OutputStream_233 *)(__t2)), (&(value)));
    __t5 = ((struct cxy_strview_178){" failed: ", 9ULL});
    OutputStream_op__lshift__strview_178_243(((struct cxy_OutputStream_233 *)(__t2)), (&(__t5)));
    __t6 = strerr_94();
    OutputStream_op__lshift__string_243(((struct cxy_OutputStream_233 *)(__t2)), (&(__t6)));
    (__t1)->msg = __t2;
    __t2 = nullptr;
    __t7 = __t1;
    __t1 = nullptr;
    __t8 = ((void *)(__t7));
    __t7 = nullptr;
    Exception_push_142(((struct cxy_Exception_137 *)(__t8)), "os", "", "setenv", "stdlib/os.cxy", 129ULL);
    __ret = ((struct __cxy_res_void){1, ((union __cxy_u_res_void){._1 = __t8})});
    goto bb_1_exit;
bb_3_if_end: ;
    __ret = ((struct __cxy_res_void){0, ((union __cxy_u_res_void){._0 = 0})});
    goto bb_1_exit;
}

void Vector_op__init__p_char_2914(struct cxy_Vector_2907__p_char * this, uint64_t initialSize) {
    uint64_t v2_es = 0;
    bool __t0 = 0;
    void * __t1 = nullptr;
    (this)->_size = 0ULL;
    (this)->_capacity = initialSize;
    if (((this)->_capacity) > (0ULL)) goto bb_2_if_then; else goto bb_3_if_else;
bb_1_exit: ;
    return;
bb_2_if_then: ;
    v2_es = Vector_elemSize__p_char_2912(this);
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
    (this)->_data = ((char * *)(__t1));
    if ((v2_es) > (0ULL)) goto bb_8_if_then; else goto bb_9_if_end;
bb_8_if_then: ;
    __cxy_assert((((this)->_data) != (nullptr)), "stdlib/vector.cxy", 62ULL, 17ULL);
bb_9_if_end: ;
    goto bb_4_if_end;
}

struct __cxy_res_String_244 readAll_3025(struct __cxy_un_string_strview_178_String_244 path, bool nonBlocking) {
    struct __cxy_res_String_244 __ret = {0};
    struct cxy_FileDescriptor_2985 v3_fd = {0};
    struct __cxy_res_FileDescriptor_2985 __t0 = {0};
    void * __t1 = nullptr;
    struct cxy_FileDescriptor_2985 __t2 = {0};
    struct cxy_FileInputStream_3012 * v7_fis = {0};
    struct cxy_FileInputStream_3012 * __t3 = {0};
    struct __cxy_res_String_244 __t4 = {0};
    struct cxy_String_244 * __t6 = {0};
    struct __cxy_res_String_244 __t7 = {0};
    bool __drop_0 = 0;
    __attribute__((unused)) bool __drop_1 = 0;
    bool __drop_2 = 0;
    bool __drop_3 = 0;
    __drop_0 = false;
    __drop_1 = false;
    __drop_2 = false;
    __drop_3 = false;
    __t0 = open_2993(__copy___cxy_un_string_strview_178_String_244(&(path)), nonBlocking, 0, 438);
    if (((__t0).tag) != (0)) goto bb_2_prop_err; else goto bb_3_prop_ok;
bb_1_exit: ;
    if (__drop_3) {
        __dtor___cxy_res_String_244(&__t7);
    }
    __drop_3 = false;
    if (__drop_2) {
        __dtor___cxy_res_String_244(&__t4);
    }
    __drop_2 = false;
    if (__drop_1) {
        __smart_ptr_drop((sptr)v7_fis);
    }
    __drop_1 = false;
    __dtor___cxy_res_FileDescriptor_2985(&__t0);
    if (__drop_0) {
        __dtor_cxy_FileDescriptor_2985(&v3_fd);
    }
    __drop_0 = false;
    __dtor___cxy_un_string_strview_178_String_244(&path);
    return __ret;
bb_2_prop_err: ;
    __t1 = ((__t0).val)._1;
    (__t0).tag = 2;
    Exception_push_142(((struct cxy_Exception_137 *)(__t1)), "os", "", "readAll", "stdlib/os.cxy", 589ULL);
    __ret = ((struct __cxy_res_String_244){1, ((union __cxy_u_res_String_244){._1 = __t1})});
    goto bb_1_exit;
bb_3_prop_ok: ;
    __t2 = ((__t0).val)._0;
    (__t0).tag = 2;
    v3_fd = __t2;
    memset(&__t2, 0, sizeof(__t2));
    __drop_0 = true;
    __t3 = ((struct cxy_FileInputStream_3012 *)__mm_alloc(&__ti_cxy_FileInputStream_3012, nullptr));
    (__t3)->__vptr = (&(g_vt_cxy_FileInputStream_3012));
    FileInputStream_op__init_3015(__t3, (v3_fd).fd, false, false);
    v7_fis = __t3;
    __t3 = nullptr;
    __drop_1 = true;
    if (nonBlocking) goto bb_4_if_then; else goto bb_5_if_else;
bb_4_if_then: ;
    __t4 = FileInputStream_readAsync_3022(v7_fis, 0ULL);
    __drop_2 = true;
    if (((__t4).tag) != (0)) goto bb_7_prop_err; else goto bb_8_prop_ok;
bb_5_if_else: ;
    __t7 = FileInputStream_readAll_3023(v7_fis);
    __drop_3 = true;
    if (((__t7).tag) != (0)) goto bb_9_prop_err; else goto bb_10_prop_ok;
    goto bb_1_exit;
bb_7_prop_err: ;
    __t1 = ((__t4).val)._1;
    (__t4).tag = 2;
    Exception_push_142(((struct cxy_Exception_137 *)(__t1)), "os", "", "readAll", "stdlib/os.cxy", 592ULL);
    __ret = ((struct __cxy_res_String_244){1, ((union __cxy_u_res_String_244){._1 = __t1})});
    goto bb_1_exit;
bb_8_prop_ok: ;
    __t6 = ((__t4).val)._0;
    (__t4).tag = 2;
    __ret = ((struct __cxy_res_String_244){0, ((union __cxy_u_res_String_244){._0 = __t6})});
    __t6 = nullptr;
    goto bb_1_exit;
bb_9_prop_err: ;
    __t1 = ((__t7).val)._1;
    (__t7).tag = 2;
    Exception_push_142(((struct cxy_Exception_137 *)(__t1)), "os", "", "readAll", "stdlib/os.cxy", 594ULL);
    __ret = ((struct __cxy_res_String_244){1, ((union __cxy_u_res_String_244){._1 = __t1})});
    goto bb_1_exit;
bb_10_prop_ok: ;
    __t6 = ((__t7).val)._0;
    (__t7).tag = 2;
    __ret = ((struct __cxy_res_String_244){0, ((union __cxy_u_res_String_244){._0 = __t6})});
    __t6 = nullptr;
    goto bb_1_exit;
}

char * OSError_what_2968(struct cxy_OSError_2966 * this) {
    char * __ret = nullptr;
    char * __t0 = nullptr;
    bool __t1 = 0;
    __t1 = String_empty_300((this)->msg);
    if (__t1) goto bb_2_tern_then; else goto bb_3_tern_else;
bb_1_exit: ;
    return __ret;
bb_2_tern_then: ;
    __t0 = "";
    goto bb_4_tern_merge;
bb_3_tern_else: ;
    __t0 = String_op__str_301((this)->msg);
bb_4_tern_merge: ;
    __ret = __t0;
    goto bb_1_exit;
}

void Vector_op__deinit__i32_2916(struct cxy_Vector_2907__i32 * this) {
    Vector_clear__i32_2915(this);
    if (((this)->_data) != (nullptr)) goto bb_2_if_then; else goto bb_3_if_end;
bb_1_exit: ;
    return;
bb_2_if_then: ;
    __free_buffer(((void *)((this)->_data)));
    (this)->_data = nullptr;
bb_3_if_end: ;
    goto bb_1_exit;
}

void Vector_op__deinit__ClosureFrame_3626_2916(struct cxy_Vector_2907__ClosureFrame_3626 * this) {
    Vector_clear__ClosureFrame_3626_2915(this);
    if (((this)->_data) != (nullptr)) goto bb_2_if_then; else goto bb_3_if_end;
bb_1_exit: ;
    return;
bb_2_if_then: ;
    __free_buffer(((void *)((this)->_data)));
    (this)->_data = nullptr;
bb_3_if_end: ;
    goto bb_1_exit;
}

void FileDescriptor_op__deinit_2990(struct cxy_FileDescriptor_2985 * this) {
    if ((this)->closeAfter) goto bb_2_if_then; else goto bb_3_if_end;
bb_1_exit: ;
    return;
bb_2_if_then: ;
    FileDescriptor_close_2989(this);
    (this)->closeAfter = false;
bb_3_if_end: ;
    goto bb_1_exit;
}

static struct __cxy_res_FileDescriptor_2985 open_2993(struct __cxy_un_string_strview_178_String_244 path, bool nonBlocking, int32_t flags, int32_t mode) {
    struct __cxy_res_FileDescriptor_2985 __ret = {0};
    char * v5_spath = nullptr;
    char v6_stackBuf[1024] = {0};
    struct cxy_String_244 * v7_heapPath = {0};
    struct cxy_String_244 * __t0 = {0};
    struct __cxy_un_string_strview_178_String_244 * __t1 = nullptr;
    char * v10_s = nullptr;
    struct cxy_IOError_2963 * __t2 = {0};
    struct cxy_IOError_2963 * __t4 = {0};
    void * __t5 = nullptr;
    struct cxy_strview_178 v15_s = {0};
    bool __t6 = 0;
    char * __t7 = nullptr;
    uint64_t __t13 = 0;
    struct cxy_String_244 * v31_s = {0};
    int32_t v36_fd = 0;
    struct cxy_strview_178 __t27 = {0};
    struct cxy_FileDescriptor_2985 __t32 = {0};
    v5_spath = nullptr;
    memset(v6_stackBuf, 0, sizeof(v6_stackBuf));
    __t0 = ((struct cxy_String_244 *)__mm_alloc(&__ti_cxy_String_244, nullptr));
    (__t0)->__vptr = (&(g_vt_cxy_String_244));
    String_op__init_249(__t0);
    v7_heapPath = __t0;
    __t0 = nullptr;
    __t1 = (&(path));
    switch ((__t1)->tag) {
        case 1: goto bb_3_match_case;
        case 2: goto bb_6_match_case;
        case 3: goto bb_17_match_case;
        default: goto bb_2_match_end;
    }
bb_1_exit: ;
    __smart_ptr_drop((sptr)v7_heapPath);
    __dtor___cxy_un_string_strview_178_String_244(&path);
    return __ret;
bb_2_match_end: ;
    v36_fd = open(v5_spath, flags, mode);
    if ((v36_fd) < (0)) goto bb_20_if_then; else goto bb_21_if_end;
bb_3_match_case: ;
    v10_s = ((__t1)->val)._1;
    if ((v10_s) == (nullptr)) goto bb_4_if_then; else goto bb_5_if_end;
bb_4_if_then: ;
    __t2 = ((struct cxy_IOError_2963 *)__mm_alloc(&__ti_cxy_IOError_2963, nullptr));
    (__t2)->__vptr = (&(g_vt_cxy_IOError_2963));
    (__t2)->name = "IOError";
    __t0 = ((struct cxy_String_244 *)__mm_alloc(&__ti_cxy_String_244, nullptr));
    (__t0)->__vptr = (&(g_vt_cxy_String_244));
    String_op__init_250(__t0, "opening file failed: path is null");
    (__t2)->msg = __t0;
    __t0 = nullptr;
    __t4 = __t2;
    __t2 = nullptr;
    __t5 = ((void *)(__t4));
    __t4 = nullptr;
    Exception_push_142(((struct cxy_Exception_137 *)(__t5)), "os", "", "open", "stdlib/os.cxy", 238ULL);
    __ret = ((struct __cxy_res_FileDescriptor_2985){1, ((union __cxy_u_res_FileDescriptor_2985){._1 = __t5})});
    goto bb_1_exit;
bb_5_if_end: ;
    v5_spath = ((char *)(v10_s));
    goto bb_2_match_end;
bb_6_match_case: ;
    v15_s = ((__t1)->val)._2;
    __t7 = strview_data_204((&(v15_s)));
    if ((__t7) == (nullptr)) goto bb_9_sc_rhs; else goto bb_10_sc_short;
bb_7_if_then: ;
    __t2 = ((struct cxy_IOError_2963 *)__mm_alloc(&__ti_cxy_IOError_2963, nullptr));
    (__t2)->__vptr = (&(g_vt_cxy_IOError_2963));
    (__t2)->name = "IOError";
    __t0 = ((struct cxy_String_244 *)__mm_alloc(&__ti_cxy_String_244, nullptr));
    (__t0)->__vptr = (&(g_vt_cxy_String_244));
    String_op__init_250(__t0, "opening file failed: path is null");
    (__t2)->msg = __t0;
    __t0 = nullptr;
    __t4 = __t2;
    __t2 = nullptr;
    __t5 = ((void *)(__t4));
    __t4 = nullptr;
    Exception_push_142(((struct cxy_Exception_137 *)(__t5)), "os", "", "open", "stdlib/os.cxy", 243ULL);
    __ret = ((struct __cxy_res_FileDescriptor_2985){1, ((union __cxy_u_res_FileDescriptor_2985){._1 = __t5})});
    goto bb_1_exit;
bb_8_if_end: ;
    __t13 = strview_size_203((&(v15_s)));
    if ((__t13) < (1024ULL)) goto bb_12_if_then; else goto bb_13_if_else;
bb_9_sc_rhs: ;
    __t13 = strview_size_203((&(v15_s)));
    __t6 = ((__t13) > (0ULL));
    goto bb_11_sc_merge;
bb_10_sc_short: ;
    __t6 = false;
bb_11_sc_merge: ;
    if (__t6) goto bb_7_if_then; else goto bb_8_if_end;
bb_12_if_then: ;
    __t13 = strview_size_203((&(v15_s)));
    if ((__t13) > (0ULL)) goto bb_15_if_then; else goto bb_16_if_end;
bb_13_if_else: ;
    __t0 = ((struct cxy_String_244 *)__mm_alloc(&__ti_cxy_String_244, nullptr));
    (__t0)->__vptr = (&(g_vt_cxy_String_244));
    __t7 = strview_data_204((&(v15_s)));
    __t13 = strview_size_203((&(v15_s)));
    String_op__init_251(__t0, __t7, __t13);
    __smart_ptr_drop((sptr)v7_heapPath);
    v7_heapPath = __t0;
    __t0 = nullptr;
    v5_spath = ((char *)(String_op__str_301(v7_heapPath)));
bb_14_if_end: ;
    goto bb_2_match_end;
bb_15_if_then: ;
    __t7 = strview_data_204((&(v15_s)));
    __t13 = strview_size_203((&(v15_s)));
    memcpy(((void *)(v6_stackBuf)), ((void *)(__t7)), __t13);
bb_16_if_end: ;
    __t13 = strview_size_203((&(v15_s)));
    (v6_stackBuf)[__cxy_bounds_check((uint64_t)(__t13), 1024ULL, "stdlib/os.cxy", 226ULL)] = 0;
    v5_spath = ((char *)(v6_stackBuf));
    goto bb_14_if_end;
bb_17_match_case: ;
    v31_s = ((__t1)->val)._3;
    if ((((void *)(v31_s))) == (nullptr)) goto bb_18_if_then; else goto bb_19_if_end;
bb_18_if_then: ;
    __t2 = ((struct cxy_IOError_2963 *)__mm_alloc(&__ti_cxy_IOError_2963, nullptr));
    (__t2)->__vptr = (&(g_vt_cxy_IOError_2963));
    (__t2)->name = "IOError";
    __t0 = ((struct cxy_String_244 *)__mm_alloc(&__ti_cxy_String_244, nullptr));
    (__t0)->__vptr = (&(g_vt_cxy_String_244));
    String_op__init_250(__t0, "opening file failed: path is null");
    (__t2)->msg = __t0;
    __t0 = nullptr;
    __t4 = __t2;
    __t2 = nullptr;
    __t5 = ((void *)(__t4));
    __t4 = nullptr;
    Exception_push_142(((struct cxy_Exception_137 *)(__t5)), "os", "", "open", "stdlib/os.cxy", 256ULL);
    __ret = ((struct __cxy_res_FileDescriptor_2985){1, ((union __cxy_u_res_FileDescriptor_2985){._1 = __t5})});
    goto bb_1_exit;
bb_19_if_end: ;
    v5_spath = ((char *)(String_op__str_301(v31_s)));
    goto bb_2_match_end;
bb_20_if_then: ;
    __t2 = ((struct cxy_IOError_2963 *)__mm_alloc(&__ti_cxy_IOError_2963, nullptr));
    (__t2)->__vptr = (&(g_vt_cxy_IOError_2963));
    (__t2)->name = "IOError";
    __t0 = ((struct cxy_String_244 *)__mm_alloc(&__ti_cxy_String_244, nullptr));
    (__t0)->__vptr = (&(g_vt_cxy_String_244));
    __t27 = ((struct cxy_strview_178){"opening file '", 14ULL});
    OutputStream_op__lshift__strview_178_243(((struct cxy_OutputStream_233 *)(__t0)), (&(__t27)));
    OutputStream_op__lshift__un_string_strview_178_String_244_243(((struct cxy_OutputStream_233 *)(__t0)), (&(path)));
    __t27 = ((struct cxy_strview_178){"' failed: ", 10ULL});
    OutputStream_op__lshift__strview_178_243(((struct cxy_OutputStream_233 *)(__t0)), (&(__t27)));
    __t7 = strerr_94();
    OutputStream_op__lshift__string_243(((struct cxy_OutputStream_233 *)(__t0)), (&(__t7)));
    (__t2)->msg = __t0;
    __t0 = nullptr;
    __t4 = __t2;
    __t2 = nullptr;
    __t5 = ((void *)(__t4));
    __t4 = nullptr;
    Exception_push_142(((struct cxy_Exception_137 *)(__t5)), "os", "", "open", "stdlib/os.cxy", 263ULL);
    __ret = ((struct __cxy_res_FileDescriptor_2985){1, ((union __cxy_u_res_FileDescriptor_2985){._1 = __t5})});
    goto bb_1_exit;
bb_21_if_end: ;
    if (nonBlocking) goto bb_22_if_then; else goto bb_23_if_end;
bb_22_if_then: ;
    setNonblocking_2972(v36_fd, false);
bb_23_if_end: ;
    __t32 = ((struct cxy_FileDescriptor_2985){0});
    __defaults_init_cxy_FileDescriptor_2985((&(__t32)));
    FileDescriptor_op__init_2988((&(__t32)), v36_fd, true);
    __ret = ((struct __cxy_res_FileDescriptor_2985){0, ((union __cxy_u_res_FileDescriptor_2985){._0 = __t32})});
    memset(&__t32, 0, sizeof(__t32));
    goto bb_1_exit;
}

struct __cxy_opt_u64 FileInputStream_read_3018(struct cxy_FileInputStream_3012 * this, void * buf, uint64_t size) {
    struct __cxy_opt_u64 __ret = {0};
    int64_t v4_bytes = 0;
    if (((this)->fd) == ((-(1)))) goto bb_2_if_then; else goto bb_3_if_end;
bb_1_exit: ;
    return __ret;
bb_2_if_then: ;
    __ret = ((struct __cxy_opt_u64){0});
    goto bb_1_exit;
bb_3_if_end: ;
    v4_bytes = read((this)->fd, buf, size);
    if ((v4_bytes) == ((-(1LL)))) goto bb_4_if_then; else goto bb_5_if_end;
bb_4_if_then: ;
    __ret = ((struct __cxy_opt_u64){0});
    goto bb_1_exit;
bb_5_if_end: ;
    __ret = ((struct __cxy_opt_u64){1, ((uint64_t)(v4_bytes))});
    goto bb_1_exit;
}

static struct __cxy_opt_u64 FileInputStream_seek_3019(struct cxy_FileInputStream_3012 * this, uint64_t off, cxy_Seek_2981 whence) {
    struct __cxy_opt_u64 __ret = {0};
    int64_t v4_pos = 0;
    v4_pos = lseek((this)->fd, ((int64_t)(off)), ((int32_t)(whence)));
    if ((v4_pos) < (0LL)) goto bb_2_if_then; else goto bb_3_if_end;
bb_1_exit: ;
    return __ret;
bb_2_if_then: ;
    __ret = ((struct __cxy_opt_u64){0});
    goto bb_1_exit;
bb_3_if_end: ;
    __ret = ((struct __cxy_opt_u64){1, ((uint64_t)(v4_pos))});
    goto bb_1_exit;
}

void FileInputStream_op__deinit_3016(struct cxy_FileInputStream_3012 * this) {
    bool __t0 = 0;
    if ((this)->closeOnDestruct) goto bb_4_sc_rhs; else goto bb_5_sc_short;
bb_1_exit: ;
    return;
bb_2_if_then: ;
    close((this)->fd);
bb_3_if_end: ;
    (this)->fd = (-(1));
    goto bb_1_exit;
bb_4_sc_rhs: ;
    __t0 = (((this)->fd) != ((-(1))));
    goto bb_6_sc_merge;
bb_5_sc_short: ;
    __t0 = false;
bb_6_sc_merge: ;
    if (__t0) goto bb_2_if_then; else goto bb_3_if_end;
}

static void FileInputStream_op__init_3015(struct cxy_FileInputStream_3012 * this, int32_t fd, bool closeOnDestruct, bool nonBlocking) {
    (this)->fd = fd;
    (this)->closeOnDestruct = closeOnDestruct;
    if (nonBlocking) goto bb_2_if_then; else goto bb_3_if_end;
bb_1_exit: ;
    return;
bb_2_if_then: ;
    setNonblocking_2972(fd, false);
bb_3_if_end: ;
    goto bb_1_exit;
}

static inline struct __cxy_res_String_244 FileInputStream_readAsync_3022(struct cxy_FileInputStream_3012 * this, uint64_t timeout) {
    struct __cxy_res_String_244 __ret = {0};
    struct cxy_String_244 * v3_str = {0};
    struct cxy_String_244 * __t0 = {0};
    struct __cxy_res_void __t1 = {0};
    void * __t2 = nullptr;
    bool __drop_0 = 0;
    __drop_0 = false;
    __t0 = ((struct cxy_String_244 *)__mm_alloc(&__ti_cxy_String_244, nullptr));
    (__t0)->__vptr = (&(g_vt_cxy_String_244));
    String_op__init_249(__t0);
    v3_str = __t0;
    __t0 = nullptr;
    __drop_0 = true;
    __t1 = FileInputStream_readAsync_3020(this, ((struct cxy_OutputStream_233 *)(v3_str)), timeout);
    if (((__t1).tag) != (0)) goto bb_2_prop_err; else goto bb_3_prop_ok;
bb_1_exit: ;
    __dtor___cxy_res_void(&__t1);
    if (__drop_0) {
        __smart_ptr_drop((sptr)v3_str);
    }
    __drop_0 = false;
    return __ret;
bb_2_prop_err: ;
    __t2 = ((__t1).val)._1;
    (__t1).tag = 2;
    Exception_push_142(((struct cxy_Exception_137 *)(__t2)), "os", "FileInputStream", "readAsync", "stdlib/os.cxy", 523ULL);
    __ret = ((struct __cxy_res_String_244){1, ((union __cxy_u_res_String_244){._1 = __t2})});
    goto bb_1_exit;
bb_3_prop_ok: ;
    __drop_0 = false;
    __ret = ((struct __cxy_res_String_244){0, ((union __cxy_u_res_String_244){._0 = v3_str})});
    v3_str = nullptr;
    goto bb_1_exit;
}

static inline struct __cxy_res_String_244 FileInputStream_readAll_3023(struct cxy_FileInputStream_3012 * this) {
    struct __cxy_res_String_244 __ret = {0};
    struct stat v2_st = {0};
    int32_t __t0 = 0;
    struct cxy_IOError_2963 * __t1 = {0};
    struct cxy_String_244 * __t2 = {0};
    struct cxy_strview_178 __t3 = {0};
    char * __t5 = nullptr;
    struct cxy_IOError_2963 * __t6 = {0};
    void * __t7 = nullptr;
    struct cxy_String_244 * v17_s = {0};
    bool __t15 = 0;
    struct __cxy_res_void __t16 = {0};
    char * v22_buf = nullptr;
    uint64_t v23_nRead = 0;
    char * v24_p = nullptr;
    struct __cxy_opt_u64 v25_tmp = {0};
    int32_t * __t18 = nullptr;
    bool __drop_0 = 0;
    __drop_0 = false;
    v2_st = ((struct stat){0});
    __t0 = fs_fstat((this)->fd, (&(v2_st)));
    if ((__t0) != (0)) goto bb_2_if_then; else goto bb_3_if_end;
bb_1_exit: ;
    if (__drop_0) {
        __smart_ptr_drop((sptr)v17_s);
    }
    __drop_0 = false;
    return __ret;
bb_2_if_then: ;
    __t1 = ((struct cxy_IOError_2963 *)__mm_alloc(&__ti_cxy_IOError_2963, nullptr));
    (__t1)->__vptr = (&(g_vt_cxy_IOError_2963));
    (__t1)->name = "IOError";
    __t2 = ((struct cxy_String_244 *)__mm_alloc(&__ti_cxy_String_244, nullptr));
    (__t2)->__vptr = (&(g_vt_cxy_String_244));
    __t3 = ((struct cxy_strview_178){"fstat(", 6ULL});
    OutputStream_op__lshift__strview_178_243(((struct cxy_OutputStream_233 *)(__t2)), (&(__t3)));
    OutputStream_op__lshift__i32_243(((struct cxy_OutputStream_233 *)(__t2)), (&((this)->fd)));
    __t3 = ((struct cxy_strview_178){") failed: ", 10ULL});
    OutputStream_op__lshift__strview_178_243(((struct cxy_OutputStream_233 *)(__t2)), (&(__t3)));
    __t5 = strerr_94();
    OutputStream_op__lshift__string_243(((struct cxy_OutputStream_233 *)(__t2)), (&(__t5)));
    (__t1)->msg = __t2;
    __t2 = nullptr;
    __t6 = __t1;
    __t1 = nullptr;
    __t7 = ((void *)(__t6));
    __t6 = nullptr;
    Exception_push_142(((struct cxy_Exception_137 *)(__t7)), "os", "FileInputStream", "readAll", "stdlib/os.cxy", 533ULL);
    __ret = ((struct __cxy_res_String_244){1, ((union __cxy_u_res_String_244){._1 = __t7})});
    goto bb_1_exit;
bb_3_if_end: ;
    if (((v2_st).st_size) > (1048576LL)) goto bb_4_if_then; else goto bb_5_if_end;
bb_4_if_then: ;
    __t1 = ((struct cxy_IOError_2963 *)__mm_alloc(&__ti_cxy_IOError_2963, nullptr));
    (__t1)->__vptr = (&(g_vt_cxy_IOError_2963));
    (__t1)->name = "IOError";
    __t2 = ((struct cxy_String_244 *)__mm_alloc(&__ti_cxy_String_244, nullptr));
    (__t2)->__vptr = (&(g_vt_cxy_String_244));
    __t3 = ((struct cxy_strview_178){"file size(=", 11ULL});
    OutputStream_op__lshift__strview_178_243(((struct cxy_OutputStream_233 *)(__t2)), (&(__t3)));
    OutputStream_op__lshift__i64_243(((struct cxy_OutputStream_233 *)(__t2)), (&((v2_st).st_size)));
    __t3 = ((struct cxy_strview_178){") to large (limit: 1mb) to read with this api", 45ULL});
    OutputStream_op__lshift__strview_178_243(((struct cxy_OutputStream_233 *)(__t2)), (&(__t3)));
    (__t1)->msg = __t2;
    __t2 = nullptr;
    __t6 = __t1;
    __t1 = nullptr;
    __t7 = ((void *)(__t6));
    __t6 = nullptr;
    Exception_push_142(((struct cxy_Exception_137 *)(__t7)), "os", "FileInputStream", "readAll", "stdlib/os.cxy", 536ULL);
    __ret = ((struct __cxy_res_String_244){1, ((union __cxy_u_res_String_244){._1 = __t7})});
    goto bb_1_exit;
bb_5_if_end: ;
    __t2 = ((struct cxy_String_244 *)__mm_alloc(&__ti_cxy_String_244, nullptr));
    (__t2)->__vptr = (&(g_vt_cxy_String_244));
    String_op__init_249(__t2);
    v17_s = __t2;
    __t2 = nullptr;
    __drop_0 = true;
    if (!((((((v2_st).st_mode) & (61440))) == (32768)))) goto bb_9_sc_short; else goto bb_8_sc_rhs;
bb_6_if_then: ;
    __t16 = FileInputStream_readAll_3024(this, ((struct cxy_OutputStream_233 *)(v17_s)));
    if (((__t16).tag) != (0)) goto bb_11_prop_err; else goto bb_12_prop_ok;
bb_7_if_end: ;
    v22_buf = String_reserve_257(v17_s, ((uint64_t)((v2_st).st_size)));
    v23_nRead = 0ULL;
    goto bb_13_while_cond;
bb_8_sc_rhs: ;
    __t15 = (((v2_st).st_size) == (0LL));
    goto bb_10_sc_merge;
bb_9_sc_short: ;
    __t15 = true;
bb_10_sc_merge: ;
    if (__t15) goto bb_6_if_then; else goto bb_7_if_end;
bb_11_prop_err: ;
    __t7 = ((__t16).val)._1;
    (__t16).tag = 2;
    Exception_push_142(((struct cxy_Exception_137 *)(__t7)), "os", "FileInputStream", "readAll", "stdlib/os.cxy", 542ULL);
    __ret = ((struct __cxy_res_String_244){1, ((union __cxy_u_res_String_244){._1 = __t7})});
    __dtor___cxy_res_void(&__t16);
    goto bb_1_exit;
bb_12_prop_ok: ;
    __drop_0 = false;
    __ret = ((struct __cxy_res_String_244){0, ((union __cxy_u_res_String_244){._0 = v17_s})});
    v17_s = nullptr;
    __dtor___cxy_res_void(&__t16);
    goto bb_1_exit;
bb_13_while_cond: ;
    if ((v23_nRead) < (((uint64_t)((v2_st).st_size)))) goto bb_14_while_body; else goto bb_15_while_end;
bb_14_while_body: ;
    v24_p = ((v22_buf) + (v23_nRead));
    v25_tmp = ((((struct cxy_FileInputStream_3012 *)(this)))->__vptr)->read(((void *)(this)), v24_p, ((((uint64_t)((v2_st).st_size))) - (v23_nRead)));
    if (!((((v25_tmp).tag) != (0)))) goto bb_16_if_then; else goto bb_17_if_end;
bb_15_while_end: ;
    String_resize_258(v17_s, v23_nRead);
    __drop_0 = false;
    __ret = ((struct __cxy_res_String_244){0, ((union __cxy_u_res_String_244){._0 = v17_s})});
    v17_s = nullptr;
    goto bb_1_exit;
bb_16_if_then: ;
    __t18 = __error();
    if (((*(__t18))) == (4)) goto bb_18_if_then; else goto bb_19_if_end;
bb_17_if_end: ;
    __cxy_opt_unwrap_check((v25_tmp).tag, "", 556ULL);
    if (((v25_tmp).val) == (0ULL)) goto bb_20_if_then; else goto bb_21_if_end;
bb_18_if_then: ;
    goto bb_13_while_cond;
bb_19_if_end: ;
    __t1 = ((struct cxy_IOError_2963 *)__mm_alloc(&__ti_cxy_IOError_2963, nullptr));
    (__t1)->__vptr = (&(g_vt_cxy_IOError_2963));
    (__t1)->name = "IOError";
    __t2 = ((struct cxy_String_244 *)__mm_alloc(&__ti_cxy_String_244, nullptr));
    (__t2)->__vptr = (&(g_vt_cxy_String_244));
    __t3 = ((struct cxy_strview_178){"error reading file ", 19ULL});
    OutputStream_op__lshift__strview_178_243(((struct cxy_OutputStream_233 *)(__t2)), (&(__t3)));
    OutputStream_op__lshift__i32_243(((struct cxy_OutputStream_233 *)(__t2)), (&((this)->fd)));
    __t3 = ((struct cxy_strview_178){": ", 2ULL});
    OutputStream_op__lshift__strview_178_243(((struct cxy_OutputStream_233 *)(__t2)), (&(__t3)));
    __t5 = strerr_94();
    OutputStream_op__lshift__string_243(((struct cxy_OutputStream_233 *)(__t2)), (&(__t5)));
    (__t1)->msg = __t2;
    __t2 = nullptr;
    __t6 = __t1;
    __t1 = nullptr;
    __t7 = ((void *)(__t6));
    __t6 = nullptr;
    Exception_push_142(((struct cxy_Exception_137 *)(__t7)), "os", "FileInputStream", "readAll", "stdlib/os.cxy", 554ULL);
    __ret = ((struct __cxy_res_String_244){1, ((union __cxy_u_res_String_244){._1 = __t7})});
    goto bb_1_exit;
bb_20_if_then: ;
    goto bb_15_while_end;
bb_21_if_end: ;
    __cxy_opt_unwrap_check((v25_tmp).tag, "", 558ULL);
    v23_nRead = ((v23_nRead) + ((v25_tmp).val));
    goto bb_13_while_cond;
}

void Vector_op__init__strview_178_2914(struct cxy_Vector_2907__strview_178 * this, uint64_t initialSize) {
    uint64_t v2_es = 0;
    bool __t0 = 0;
    void * __t1 = nullptr;
    (this)->_size = 0ULL;
    (this)->_capacity = initialSize;
    if (((this)->_capacity) > (0ULL)) goto bb_2_if_then; else goto bb_3_if_else;
bb_1_exit: ;
    return;
bb_2_if_then: ;
    v2_es = Vector_elemSize__strview_178_2912(this);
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
    (this)->_data = ((struct cxy_strview_178 *)(__t1));
    if ((v2_es) > (0ULL)) goto bb_8_if_then; else goto bb_9_if_end;
bb_8_if_then: ;
    __cxy_assert((((this)->_data) != (nullptr)), "stdlib/vector.cxy", 62ULL, 17ULL);
bb_9_if_end: ;
    goto bb_4_if_end;
}

int32_t stat_2969(char * path, struct stat * s) {
    int32_t __ret = 0;
    int32_t __t0 = 0;
    __t0 = fs_stat(((char *)(path)), s);
    __ret = __t0;
    return __ret;
}

int32_t lstat_2971(char * path, struct stat * s) {
    int32_t __ret = 0;
    int32_t __t0 = 0;
    __t0 = fs_lstat(((char *)(path)), s);
    __ret = __t0;
    return __ret;
}

void Vector_op__idx_assign__Inst_3582_2926(struct cxy_Vector_2907__Inst_3582 * this, int32_t index, struct cxy_Inst_3582 value) {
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

struct cxy_Span_3592 * Vector_op__idx__Span_3592_2925(struct cxy_Vector_2907__Span_3592 * this, int32_t index) {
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
    __cxy_check(__t0, "stdlib/vector.cxy", 191ULL, 9ULL);
    __ret = (&(((this)->_data)[index]));
    goto bb_1_exit;
}

static inline void FileDescriptor_close_2989(struct cxy_FileDescriptor_2985 * this) {
    int32_t v1_f = 0;
    if (((this)->fd) != ((-(1)))) goto bb_2_if_then; else goto bb_3_if_end;
bb_1_exit: ;
    return;
bb_2_if_then: ;
    v1_f = (this)->fd;
    (this)->fd = (-(1));
    close(v1_f);
bb_3_if_end: ;
    goto bb_1_exit;
}

char * IOError_what_2965(struct cxy_IOError_2963 * this) {
    char * __ret = nullptr;
    char * __t0 = nullptr;
    bool __t1 = 0;
    __t1 = String_empty_300((this)->msg);
    if (__t1) goto bb_2_tern_then; else goto bb_3_tern_else;
bb_1_exit: ;
    return __ret;
bb_2_tern_then: ;
    __t0 = "";
    goto bb_4_tern_merge;
bb_3_tern_else: ;
    __t0 = String_op__str_301((this)->msg);
bb_4_tern_merge: ;
    __ret = __t0;
    goto bb_1_exit;
}

static inline bool setNonblocking_2972(int32_t fd, bool blocking) {
    bool __ret = 0;
    int32_t v3_flags = 0;
    int32_t __t0 = 0;
    int32_t __t1 = 0;
    v3_flags = fcntl(fd, 3, 0);
    if ((v3_flags) == ((-(1)))) goto bb_2_if_then; else goto bb_3_if_end;
bb_1_exit: ;
    return __ret;
bb_2_if_then: ;
    __ret = false;
    goto bb_1_exit;
bb_3_if_end: ;
    if (blocking) goto bb_4_tern_then; else goto bb_5_tern_else;
bb_4_tern_then: ;
    __t0 = ((v3_flags) & ((~(((uint32_t)(4))))));
    goto bb_6_tern_merge;
bb_5_tern_else: ;
    __t0 = ((v3_flags) | (4));
bb_6_tern_merge: ;
    v3_flags = __t0;
    __t1 = fcntl(fd, 4, v3_flags);
    __ret = ((__t1) == (0));
    goto bb_1_exit;
}

static void FileDescriptor_op__init_2988(struct cxy_FileDescriptor_2985 * this, int32_t fd, bool closeAfter) {
    (this)->fd = fd;
    (this)->closeAfter = closeAfter;
    return;
}

static struct __cxy_res_void FileInputStream_readAsync_3020(struct cxy_FileInputStream_3012 * this, struct cxy_OutputStream_233 * os, uint64_t timeout) {
    struct __cxy_res_void __ret = {0};
    char v4_buf[4092] = {0};
    struct __cxy_opt_u64 v5_tmp = {0};
    int32_t * __t0 = nullptr;
    bool __t1 = 0;
    Status v10_ret = 0;
    struct cxy_IOError_2963 * __t11 = {0};
    struct cxy_String_244 * __t12 = {0};
    struct cxy_strview_178 __t13 = {0};
    char * __t15 = nullptr;
    struct cxy_IOError_2963 * __t16 = {0};
    void * __t17 = nullptr;
    memset(v4_buf, 0, sizeof(v4_buf));
    goto bb_2_while_cond;
bb_1_exit: ;
    return __ret;
bb_2_while_cond: ;
    if (true) goto bb_3_while_body; else goto bb_4_while_end;
bb_3_while_body: ;
    v5_tmp = ((((struct cxy_FileInputStream_3012 *)(this)))->__vptr)->read(((void *)(this)), v4_buf, 4092);
    if (!((((v5_tmp).tag) != (0)))) goto bb_5_if_then; else goto bb_6_if_end;
bb_4_while_end: ;
    __ret = ((struct __cxy_res_void){0, ((union __cxy_u_res_void){._0 = 0})});
    goto bb_1_exit;
bb_5_if_then: ;
    __t0 = __error();
    if (((*(__t0))) == (4)) goto bb_7_if_then; else goto bb_8_if_end;
bb_6_if_end: ;
    __cxy_opt_unwrap_check((v5_tmp).tag, "", 485ULL);
    if (((v5_tmp).val) == (0ULL)) goto bb_16_if_then; else goto bb_17_if_end;
bb_7_if_then: ;
    goto bb_2_while_cond;
bb_8_if_end: ;
    __t0 = __error();
    if (((*(__t0))) == (35)) goto bb_12_sc_short; else goto bb_11_sc_rhs;
bb_9_if_then: ;
    v10_ret = __fdWaitRead_3163((this)->fd, timeout);
    if ((v10_ret) != (1)) goto bb_14_if_then; else goto bb_15_if_end;
bb_10_if_end: ;
    __t11 = ((struct cxy_IOError_2963 *)__mm_alloc(&__ti_cxy_IOError_2963, nullptr));
    (__t11)->__vptr = (&(g_vt_cxy_IOError_2963));
    (__t11)->name = "IOError";
    __t12 = ((struct cxy_String_244 *)__mm_alloc(&__ti_cxy_String_244, nullptr));
    (__t12)->__vptr = (&(g_vt_cxy_String_244));
    __t13 = ((struct cxy_strview_178){"reading from file ", 18ULL});
    OutputStream_op__lshift__strview_178_243(((struct cxy_OutputStream_233 *)(__t12)), (&(__t13)));
    OutputStream_op__lshift__i32_243(((struct cxy_OutputStream_233 *)(__t12)), (&((this)->fd)));
    __t13 = ((struct cxy_strview_178){" failed: ", 9ULL});
    OutputStream_op__lshift__strview_178_243(((struct cxy_OutputStream_233 *)(__t12)), (&(__t13)));
    __t15 = strerr_94();
    OutputStream_op__lshift__string_243(((struct cxy_OutputStream_233 *)(__t12)), (&(__t15)));
    (__t11)->msg = __t12;
    __t12 = nullptr;
    __t16 = __t11;
    __t11 = nullptr;
    __t17 = ((void *)(__t16));
    __t16 = nullptr;
    Exception_push_142(((struct cxy_Exception_137 *)(__t17)), "os", "FileInputStream", "readAsync", "stdlib/os.cxy", 482ULL);
    __ret = ((struct __cxy_res_void){1, ((union __cxy_u_res_void){._1 = __t17})});
    goto bb_1_exit;
bb_11_sc_rhs: ;
    __t0 = __error();
    __t1 = (((*(__t0))) == (35));
    goto bb_13_sc_merge;
bb_12_sc_short: ;
    __t1 = true;
bb_13_sc_merge: ;
    if (__t1) goto bb_9_if_then; else goto bb_10_if_end;
bb_14_if_then: ;
    __t11 = ((struct cxy_IOError_2963 *)__mm_alloc(&__ti_cxy_IOError_2963, nullptr));
    (__t11)->__vptr = (&(g_vt_cxy_IOError_2963));
    (__t11)->name = "IOError";
    __t12 = ((struct cxy_String_244 *)__mm_alloc(&__ti_cxy_String_244, nullptr));
    (__t12)->__vptr = (&(g_vt_cxy_String_244));
    __t13 = ((struct cxy_strview_178){"Waiting for file ", 17ULL});
    OutputStream_op__lshift__strview_178_243(((struct cxy_OutputStream_233 *)(__t12)), (&(__t13)));
    OutputStream_op__lshift__i32_243(((struct cxy_OutputStream_233 *)(__t12)), (&((this)->fd)));
    __t13 = ((struct cxy_strview_178){" to be readable failed: ", 24ULL});
    OutputStream_op__lshift__strview_178_243(((struct cxy_OutputStream_233 *)(__t12)), (&(__t13)));
    __t15 = waitErrorReason_3007(v10_ret);
    OutputStream_op__lshift__string_243(((struct cxy_OutputStream_233 *)(__t12)), (&(__t15)));
    (__t11)->msg = __t12;
    __t12 = nullptr;
    __t16 = __t11;
    __t11 = nullptr;
    __t17 = ((void *)(__t16));
    __t16 = nullptr;
    Exception_push_142(((struct cxy_Exception_137 *)(__t17)), "os", "FileInputStream", "readAsync", "stdlib/os.cxy", 479ULL);
    __ret = ((struct __cxy_res_void){1, ((union __cxy_u_res_void){._1 = __t17})});
    goto bb_1_exit;
bb_15_if_end: ;
    goto bb_2_while_cond;
bb_16_if_then: ;
    goto bb_1_exit;
bb_17_if_end: ;
    __cxy_opt_unwrap_check((v5_tmp).tag, "", 488ULL);
    ((((struct cxy_OutputStream_233 *)(os)))->__vptr)->append(((void *)(os)), v4_buf, (v5_tmp).val);
    goto bb_2_while_cond;
}

static struct __cxy_res_void FileInputStream_readAll_3024(struct cxy_FileInputStream_3012 * this, struct cxy_OutputStream_233 * os) {
    struct __cxy_res_void __ret = {0};
    char v3_buf[4092] = {0};
    struct __cxy_opt_u64 v4_tmp = {0};
    int32_t * __t0 = nullptr;
    struct cxy_IOError_2963 * __t1 = {0};
    struct cxy_String_244 * __t2 = {0};
    struct cxy_strview_178 __t3 = {0};
    char * __t4 = nullptr;
    struct cxy_IOError_2963 * __t5 = {0};
    void * __t6 = nullptr;
    memset(v3_buf, 0, sizeof(v3_buf));
    goto bb_2_while_cond;
bb_1_exit: ;
    return __ret;
bb_2_while_cond: ;
    if (true) goto bb_3_while_body; else goto bb_4_while_end;
bb_3_while_body: ;
    v4_tmp = ((((struct cxy_FileInputStream_3012 *)(this)))->__vptr)->read(((void *)(this)), v3_buf, 4092);
    if (!((((v4_tmp).tag) != (0)))) goto bb_5_if_then; else goto bb_6_if_end;
bb_4_while_end: ;
    __ret = ((struct __cxy_res_void){0, ((union __cxy_u_res_void){._0 = 0})});
    goto bb_1_exit;
bb_5_if_then: ;
    __t0 = __error();
    if (((*(__t0))) == (4)) goto bb_7_if_then; else goto bb_8_if_end;
bb_6_if_end: ;
    __cxy_opt_unwrap_check((v4_tmp).tag, "", 575ULL);
    if (((v4_tmp).val) == (0ULL)) goto bb_9_if_then; else goto bb_10_if_end;
bb_7_if_then: ;
    goto bb_2_while_cond;
bb_8_if_end: ;
    __t1 = ((struct cxy_IOError_2963 *)__mm_alloc(&__ti_cxy_IOError_2963, nullptr));
    (__t1)->__vptr = (&(g_vt_cxy_IOError_2963));
    (__t1)->name = "IOError";
    __t2 = ((struct cxy_String_244 *)__mm_alloc(&__ti_cxy_String_244, nullptr));
    (__t2)->__vptr = (&(g_vt_cxy_String_244));
    __t3 = ((struct cxy_strview_178){"reading command output failed: ", 31ULL});
    OutputStream_op__lshift__strview_178_243(((struct cxy_OutputStream_233 *)(__t2)), (&(__t3)));
    __t4 = strerr_94();
    OutputStream_op__lshift__string_243(((struct cxy_OutputStream_233 *)(__t2)), (&(__t4)));
    (__t1)->msg = __t2;
    __t2 = nullptr;
    __t5 = __t1;
    __t1 = nullptr;
    __t6 = ((void *)(__t5));
    __t5 = nullptr;
    Exception_push_142(((struct cxy_Exception_137 *)(__t6)), "os", "FileInputStream", "readAll", "stdlib/os.cxy", 573ULL);
    __ret = ((struct __cxy_res_void){1, ((union __cxy_u_res_void){._1 = __t6})});
    goto bb_1_exit;
bb_9_if_then: ;
    goto bb_1_exit;
bb_10_if_end: ;
    __cxy_opt_unwrap_check((v4_tmp).tag, "", 578ULL);
    ((((struct cxy_OutputStream_233 *)(os)))->__vptr)->append(((void *)(os)), v3_buf, (v4_tmp).val);
    goto bb_2_while_cond;
}

void Vector_op__deinit__bool_2916(struct cxy_Vector_2907__bool * this) {
    Vector_clear__bool_2915(this);
    if (((this)->_data) != (nullptr)) goto bb_2_if_then; else goto bb_3_if_end;
bb_1_exit: ;
    return;
bb_2_if_then: ;
    __free_buffer(((void *)((this)->_data)));
    (this)->_data = nullptr;
bb_3_if_end: ;
    goto bb_1_exit;
}

int32_t Vector_pop__i32_2919(struct cxy_Vector_2907__i32 * this) {
    int32_t __ret = 0;
    int32_t v2_item = 0;
    __cxy_assert((((this)->_size) > (0ULL)), "stdlib/vector.cxy", 105ULL, 9ULL);
    (((this)->_size)--);
    v2_item = ((this)->_data)[(this)->_size];
    __ret = v2_item;
    return __ret;
}

void Vector_op__init__BoundsThread_3620_2914(struct cxy_Vector_2907__BoundsThread_3620 * this, uint64_t initialSize) {
    uint64_t v2_es = 0;
    bool __t0 = 0;
    void * __t1 = nullptr;
    (this)->_size = 0ULL;
    (this)->_capacity = initialSize;
    if (((this)->_capacity) > (0ULL)) goto bb_2_if_then; else goto bb_3_if_else;
bb_1_exit: ;
    return;
bb_2_if_then: ;
    v2_es = Vector_elemSize__BoundsThread_3620_2912(this);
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
    (this)->_data = ((struct cxy_BoundsThread_3620 *)(__t1));
    if ((v2_es) > (0ULL)) goto bb_8_if_then; else goto bb_9_if_end;
bb_8_if_then: ;
    __cxy_assert((((this)->_data) != (nullptr)), "stdlib/vector.cxy", 62ULL, 17ULL);
bb_9_if_end: ;
    goto bb_4_if_end;
}

void Vector_op__init__CaptureThread_3623_2914(struct cxy_Vector_2907__CaptureThread_3623 * this, uint64_t initialSize) {
    uint64_t v2_es = 0;
    bool __t0 = 0;
    void * __t1 = nullptr;
    (this)->_size = 0ULL;
    (this)->_capacity = initialSize;
    if (((this)->_capacity) > (0ULL)) goto bb_2_if_then; else goto bb_3_if_else;
bb_1_exit: ;
    return;
bb_2_if_then: ;
    v2_es = Vector_elemSize__CaptureThread_3623_2912(this);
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
    (this)->_data = ((struct cxy_CaptureThread_3623 *)(__t1));
    if ((v2_es) > (0ULL)) goto bb_8_if_then; else goto bb_9_if_end;
bb_8_if_then: ;
    __cxy_assert((((this)->_data) != (nullptr)), "stdlib/vector.cxy", 62ULL, 17ULL);
bb_9_if_end: ;
    goto bb_4_if_end;
}

void Vector_push__CaptureThread_3623_2917(struct cxy_Vector_2907__CaptureThread_3623 * this, struct cxy_CaptureThread_3623 item) {
    Vector_grow__CaptureThread_3623_2913(this);
    ((this)->_data)[(this)->_size] = item;
    (((this)->_size)++);
    return;
}

static char * waitErrorReason_3007(int32_t ret) {
    char * __ret = nullptr;
    if ((ret) == ((-(2)))) goto bb_2_if_then; else goto bb_3_if_end;
bb_1_exit: ;
    return __ret;
bb_2_if_then: ;
    __ret = "cancelled";
    goto bb_1_exit;
bb_3_if_end: ;
    if ((ret) == (0)) goto bb_4_if_then; else goto bb_5_if_end;
bb_4_if_then: ;
    __ret = "timed out";
    goto bb_1_exit;
bb_5_if_end: ;
    __ret = "event loop wait failed";
    goto bb_1_exit;
}

static inline void Vector_clear__bool_2915(struct cxy_Vector_2907__bool * this) {
    (this)->_size = 0ULL;
    return;
}

void Vector_grow__u32_2913(struct cxy_Vector_2907__u32 * this) {
    uint64_t v1_newCap = 0;
    uint64_t __t0 = 0;
    uint64_t v3_es = 0;
    bool __t1 = 0;
    uint32_t * v5_newData = nullptr;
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
    v3_es = Vector_elemSize__u32_2912(this);
    if ((v3_es) == (0ULL)) goto bb_8_sc_short;
    __t1 = ((v1_newCap) <= (__cxy_udiv64(((~(0ULL))), (v3_es), "stdlib/vector.cxy", 33ULL)));
    goto bb_9_sc_merge;
bb_8_sc_short: ;
    __t1 = true;
bb_9_sc_merge: ;
    __cxy_assert(__t1, "stdlib/vector.cxy", 39ULL, 13ULL);
    __t2 = __realloc_buffer(((void *)((this)->_data)), ((v3_es) * (v1_newCap)));
    v5_newData = ((uint32_t *)(__t2));
    if ((v3_es) > (0ULL)) goto bb_10_if_then; else goto bb_11_if_end;
bb_10_if_then: ;
    __cxy_assert(((v5_newData) != (nullptr)), "stdlib/vector.cxy", 42ULL, 17ULL);
bb_11_if_end: ;
    (this)->_data = v5_newData;
    (this)->_capacity = v1_newCap;
    goto bb_3_if_end;
}

struct __cxy_res_strview_178 getenv_2973(char * name, char * def) {
    struct __cxy_res_strview_178 __ret = {0};
    char * v3_value = nullptr;
    struct cxy_OSError_2966 * __t0 = {0};
    struct cxy_String_244 * __t1 = {0};
    struct cxy_strview_178 __t2 = {0};
    struct cxy_strview_178 __t3 = {0};
    struct cxy_OSError_2966 * __t4 = {0};
    void * __t5 = nullptr;
    struct cxy_strview_178 __t6 = {0};
    v3_value = ((char *)(getenv(((char *)(name)))));
    if ((v3_value) == (nullptr)) goto bb_2_if_then; else goto bb_3_if_end;
bb_1_exit: ;
    return __ret;
bb_2_if_then: ;
    if ((def) == (nullptr)) goto bb_4_if_then; else goto bb_5_if_end;
bb_3_if_end: ;
    __t6 = ((struct cxy_strview_178){0});
    strview_op__init_182((&(__t6)), v3_value);
    __ret = ((struct __cxy_res_strview_178){0, ((union __cxy_u_res_strview_178){._0 = __t6})});
    goto bb_1_exit;
bb_4_if_then: ;
    __t0 = ((struct cxy_OSError_2966 *)__mm_alloc(&__ti_cxy_OSError_2966, nullptr));
    (__t0)->__vptr = (&(g_vt_cxy_OSError_2966));
    (__t0)->name = "OSError";
    __t1 = ((struct cxy_String_244 *)__mm_alloc(&__ti_cxy_String_244, nullptr));
    (__t1)->__vptr = (&(g_vt_cxy_String_244));
    __t2 = ((struct cxy_strview_178){"environment variable ", 21ULL});
    OutputStream_op__lshift__strview_178_243(((struct cxy_OutputStream_233 *)(__t1)), (&(__t2)));
    OutputStream_op__lshift__string_243(((struct cxy_OutputStream_233 *)(__t1)), (&(name)));
    __t3 = ((struct cxy_strview_178){" does not exist", 15ULL});
    OutputStream_op__lshift__strview_178_243(((struct cxy_OutputStream_233 *)(__t1)), (&(__t3)));
    (__t0)->msg = __t1;
    __t1 = nullptr;
    __t4 = __t0;
    __t0 = nullptr;
    __t5 = ((void *)(__t4));
    __t4 = nullptr;
    Exception_push_142(((struct cxy_Exception_137 *)(__t5)), "os", "", "getenv", "stdlib/os.cxy", 118ULL);
    __ret = ((struct __cxy_res_strview_178){1, ((union __cxy_u_res_strview_178){._1 = __t5})});
    goto bb_1_exit;
bb_5_if_end: ;
    v3_value = def;
    goto bb_3_if_end;
}

void Atomic_store__i64_3230(struct cxy_Atomic_3225__i64 * this, int64_t value, cxy_MemoryOrder_3218 order) {
    bool __t0 = 0;
    int32_t v4_ord = 0;
    int32_t __t1 = 0;
    int32_t __t2 = 0;
    if ((order) != (2)) goto bb_2_sc_rhs; else goto bb_3_sc_short;
bb_1_exit: ;
    return;
bb_2_sc_rhs: ;
    __t0 = ((order) != (4));
    goto bb_4_sc_merge;
bb_3_sc_short: ;
    __t0 = false;
bb_4_sc_merge: ;
    __cxy_assert(__t0, "stdlib/atomic.cxy", 73ULL, 9ULL);
    if ((order) == (4)) goto bb_5_tern_then; else goto bb_6_tern_else;
bb_5_tern_then: ;
    __t1 = ((int32_t)(3));
    goto bb_7_tern_merge;
bb_6_tern_else: ;
    if ((order) == (2)) goto bb_8_tern_then; else goto bb_9_tern_else;
bb_7_tern_merge: ;
    v4_ord = __t1;
    __atomic_store_n((&((this)->_value)), value, v4_ord);
    goto bb_1_exit;
bb_8_tern_then: ;
    __t2 = ((int32_t)(0));
    goto bb_10_tern_merge;
bb_9_tern_else: ;
    __t2 = ((int32_t)(order));
bb_10_tern_merge: ;
    __t1 = __t2;
    goto bb_7_tern_merge;
}

bool Atomic_load__bool_3229(struct cxy_Atomic_3225__bool * this, cxy_MemoryOrder_3218 order) {
    bool __ret = 0;
    bool __t0 = 0;
    int32_t v4_ord = 0;
    bool __t1 = 0;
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

void Atomic_op__init__i64_3227(struct cxy_Atomic_3225__i64 * this, int64_t value) {
    (this)->_value = value;
    return;
}

void Atomic_op__init__i32_3228(struct cxy_Atomic_3225__i32 * this) {
    (this)->_value = 0;
    return;
}

#if defined(__clang__)
#pragma clang diagnostic pop
#elif defined(__GNUC__)
#pragma GCC diagnostic pop
#else
#error "Unsupported compiler"
#endif

