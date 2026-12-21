#ifndef CXY_STDLIB_COMPRESS_H
#define CXY_STDLIB_COMPRESS_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    CXY_Z_RAW  = 0,
    CXY_Z_ZLIB = 1,
    CXY_Z_GZIP = 2
} CxyZFormat;

typedef enum {
    CXY_Z_NO_FLUSH   = 0,
    CXY_Z_SYNC_FLUSH = 2,
    CXY_Z_FINISH     = 4
} CxyZFlush;

typedef enum {
    CXY_Z_OK           =  0,
    CXY_Z_DONE         =  1,
    CXY_Z_BUF_ERROR    =  2,
    CXY_Z_DATA_ERROR   = -1,
    CXY_Z_FORMAT_ERROR = -2,
    CXY_Z_CHECK_ERROR  = -3,
    CXY_Z_MEM_ERROR    = -4,
    CXY_Z_ARG_ERROR    = -5
} CxyZStatus;

typedef struct CxyZAlloc {
    void *ctx;
    void *(*alloc)(void *ctx, size_t size);
    void *(*calloc)(void *ctx, size_t count, size_t size);
    void *(*realloc)(void *ctx, void *ptr, size_t size);
    void (*free)(void *ctx, void *ptr);
} CxyZAlloc;

// Streaming deflate / inflate (raw, zlib, gzip with full RFC 1952 + multi-member support)
void *cxy_z_deflate_new(int level, int format, const CxyZAlloc *alloc);
void *cxy_z_inflate_new(int format, const CxyZAlloc *alloc);

int cxy_z_deflate(
    void *state,
    const void *in_buf,
    size_t in_len,
    void *out_buf,
    size_t out_cap,
    int flush,
    size_t *consumed,
    size_t *produced
);

int cxy_z_inflate(
    void *state,
    const void *in_buf,
    size_t in_len,
    void *out_buf,
    size_t out_cap,
    size_t *consumed,
    size_t *produced
);

void cxy_z_free(void *state);

// Checksums
uint32_t cxy_z_crc32(uint32_t seed, const void *data, size_t len);
uint32_t cxy_z_adler32(uint32_t seed, const void *data, size_t len);

// ZIP archive reader (backed by miniz_zip)
void *cxy_zip_open_file(const char *path, const CxyZAlloc *alloc);
void *cxy_zip_open_mem(const void *data, size_t len, const CxyZAlloc *alloc);
void  cxy_zip_close(void *zip);
uint32_t cxy_zip_entry_count(void *zip);
int   cxy_zip_entry_info(
    void *zip,
    uint32_t index,
    char *name_buf,
    size_t name_cap,
    size_t *out_name_len,
    uint64_t *out_uncomp_size,
    uint64_t *out_comp_size,
    int *out_is_dir
);

typedef int (*CxyZipWriteCb)(void *user_data, const void *chunk, size_t len);
int cxy_zip_extract_cb(void *zip, uint32_t index, CxyZipWriteCb cb, void *user_data);

#ifdef __cplusplus
}
#endif

#endif // CXY_STDLIB_COMPRESS_H
