#include "compress.h"

#include <stdlib.h>
#include <string.h>

#define MINIZ_NO_ZLIB_COMPATIBLE_NAMES
#define MINIZ_NO_TIME

#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wunused-function"
#pragma clang diagnostic ignored "-Wunused-parameter"
#pragma clang diagnostic ignored "-Wsign-compare"
#pragma clang diagnostic ignored "-Wmissing-field-initializers"
#pragma clang diagnostic ignored "-Wtype-limits"
#elif defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#pragma GCC diagnostic ignored "-Wunused-parameter"
#pragma GCC diagnostic ignored "-Wsign-compare"
#pragma GCC diagnostic ignored "-Wmissing-field-initializers"
#pragma GCC diagnostic ignored "-Wtype-limits"
#endif

#include "miniz.c"

#if defined(__clang__)
#pragma clang diagnostic pop
#elif defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

// RFC 1952 gzip header flags
#define GZ_FHCRC    0x02u
#define GZ_FEXTRA   0x04u
#define GZ_FNAME    0x08u
#define GZ_FCOMMENT 0x10u
#define GZ_FRESERVED 0xE0u

typedef enum {
    CXY_GZ_HDR_FIXED = 0,
    CXY_GZ_HDR_EXTRA_LEN,
    CXY_GZ_HDR_EXTRA,
    CXY_GZ_HDR_FNAME,
    CXY_GZ_HDR_FCOMMENT,
    CXY_GZ_HDR_FHCRC,
    CXY_GZ_DATA,
    CXY_GZ_TRAILER,
    CXY_GZ_DONE
} CxyGzState;

static void *default_alloc(void *ctx, size_t size) {
    (void)ctx;
    return malloc(size ? size : 1);
}

static void *default_calloc(void *ctx, size_t count, size_t size) {
    (void)ctx;
    return calloc(count ? count : 1, size ? size : 1);
}

static void *default_realloc(void *ctx, void *ptr, size_t size) {
    (void)ctx;
    return realloc(ptr, size ? size : 1);
}

static void default_free(void *ctx, void *ptr) {
    (void)ctx;
    free(ptr);
}

static CxyZAlloc resolve_alloc(const CxyZAlloc *alloc) {
    if (alloc && alloc->alloc && alloc->calloc && alloc->realloc && alloc->free) {
        return *alloc;
    }
    CxyZAlloc fallback = { NULL, default_alloc, default_calloc, default_realloc, default_free };
    return fallback;
}

static void *cxy_mz_alloc(void *opaque, size_t items, size_t size) {
    if (size != 0 && items > SIZE_MAX / size) {
        return NULL;
    }
    CxyZAlloc *a = (CxyZAlloc *)opaque;
    return a->calloc(a->ctx, items, size);
}

static void *cxy_mz_realloc(void *opaque, void *address, size_t items, size_t size) {
    if (size != 0 && items > SIZE_MAX / size) {
        return NULL;
    }
    CxyZAlloc *a = (CxyZAlloc *)opaque;
    return a->realloc(a->ctx, address, items * size);
}

static void cxy_mz_free(void *opaque, void *address) {
    if (!address) return;
    CxyZAlloc *a = (CxyZAlloc *)opaque;
    a->free(a->ctx, address);
}

typedef struct {
    CxyZAlloc alloc;
    mz_stream mz;
    int is_deflate;
    int format;
    int finished;

    // Gzip streaming state
    CxyGzState gz_state;
    uint8_t gz_buf[10];
    size_t gz_pos;
    uint8_t gz_flags;
    uint16_t gz_extra_rem;
    uint32_t gz_hdr_crc;
    uint32_t gz_crc;
    uint32_t gz_isize;
} CxyZState;

typedef struct {
    CxyZAlloc alloc;
    mz_zip_archive zip;
} CxyZipHandle;

static inline uint32_t read_le32(const uint8_t *p) {
    return (uint32_t)p[0] |
           ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) |
           ((uint32_t)p[3] << 24);
}

static inline void write_le32(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)((v >> 8) & 0xFFu);
    p[2] = (uint8_t)((v >> 16) & 0xFFu);
    p[3] = (uint8_t)((v >> 24) & 0xFFu);
}

static int map_mz_error(int rc) {
    switch (rc) {
        case MZ_OK:           return CXY_Z_OK;
        case MZ_STREAM_END:   return CXY_Z_DONE;
        case MZ_BUF_ERROR:    return CXY_Z_BUF_ERROR;
        case MZ_MEM_ERROR:    return CXY_Z_MEM_ERROR;
        case MZ_PARAM_ERROR:  return CXY_Z_ARG_ERROR;
        case MZ_DATA_ERROR:   return CXY_Z_DATA_ERROR;
        default:              return CXY_Z_DATA_ERROR;
    }
}

void *cxy_z_deflate_new(int level, int format, const CxyZAlloc *alloc_in) {
    if (level < 0 || level > 9) {
        return NULL;
    }
    if (format != CXY_Z_RAW && format != CXY_Z_ZLIB && format != CXY_Z_GZIP) {
        return NULL;
    }
    CxyZAlloc alloc = resolve_alloc(alloc_in);
    CxyZState *s = (CxyZState *)alloc.calloc(alloc.ctx, 1, sizeof(CxyZState));
    if (!s) {
        return NULL;
    }
    s->alloc = alloc;
    s->mz.zalloc = cxy_mz_alloc;
    s->mz.zfree = cxy_mz_free;
    s->mz.opaque = &s->alloc;
    s->is_deflate = 1;
    s->format = format;
    int wbits = (format == CXY_Z_ZLIB) ? MZ_DEFAULT_WINDOW_BITS : -MZ_DEFAULT_WINDOW_BITS;
    int rc = mz_deflateInit2(&s->mz, level, MZ_DEFLATED, wbits, 8, MZ_DEFAULT_STRATEGY);
    if (rc != MZ_OK) {
        alloc.free(alloc.ctx, s);
        return NULL;
    }
    if (format == CXY_Z_GZIP) {
        // Deterministic 10-byte RFC 1952 header: ID1=1f ID2=8b CM=8 FLG=0 MTIME=0 XFL=0 OS=255
        s->gz_buf[0] = 0x1Fu;
        s->gz_buf[1] = 0x8Bu;
        s->gz_buf[2] = 0x08u;
        s->gz_buf[3] = 0x00u;
        s->gz_buf[4] = 0x00u;
        s->gz_buf[5] = 0x00u;
        s->gz_buf[6] = 0x00u;
        s->gz_buf[7] = 0x00u;
        s->gz_buf[8] = 0x00u;
        s->gz_buf[9] = 0xFFu;
        s->gz_pos = 0;
        s->gz_state = CXY_GZ_HDR_FIXED;
        s->gz_crc = (uint32_t)mz_crc32(0, NULL, 0);
        s->gz_isize = 0;
    }
    return s;
}

void *cxy_z_inflate_new(int format, const CxyZAlloc *alloc_in) {
    if (format != CXY_Z_RAW && format != CXY_Z_ZLIB && format != CXY_Z_GZIP) {
        return NULL;
    }
    CxyZAlloc alloc = resolve_alloc(alloc_in);
    CxyZState *s = (CxyZState *)alloc.calloc(alloc.ctx, 1, sizeof(CxyZState));
    if (!s) {
        return NULL;
    }
    s->alloc = alloc;
    s->mz.zalloc = cxy_mz_alloc;
    s->mz.zfree = cxy_mz_free;
    s->mz.opaque = &s->alloc;
    s->is_deflate = 0;
    s->format = format;
    int wbits = (format == CXY_Z_ZLIB) ? MZ_DEFAULT_WINDOW_BITS : -MZ_DEFAULT_WINDOW_BITS;
    int rc = mz_inflateInit2(&s->mz, wbits);
    if (rc != MZ_OK) {
        alloc.free(alloc.ctx, s);
        return NULL;
    }
    if (format == CXY_Z_GZIP) {
        s->gz_state = CXY_GZ_HDR_FIXED;
        s->gz_pos = 0;
        s->gz_hdr_crc = (uint32_t)mz_crc32(0, NULL, 0);
        s->gz_crc = (uint32_t)mz_crc32(0, NULL, 0);
        s->gz_isize = 0;
    }
    return s;
}

int cxy_z_deflate(
    void *state_ptr,
    const void *in_buf,
    size_t in_len,
    void *out_buf,
    size_t out_cap,
    int flush,
    size_t *consumed,
    size_t *produced
) {
    if (consumed) *consumed = 0;
    if (produced) *produced = 0;
    if (!state_ptr || (in_len > 0 && !in_buf) || (out_cap > 0 && !out_buf)) {
        return CXY_Z_ARG_ERROR;
    }
    CxyZState *s = (CxyZState *)state_ptr;
    if (!s->is_deflate) {
        return CXY_Z_ARG_ERROR;
    }
    if (s->finished) {
        return CXY_Z_DONE;
    }

    int mz_flush = MZ_NO_FLUSH;
    if (flush == CXY_Z_SYNC_FLUSH) mz_flush = MZ_SYNC_FLUSH;
    else if (flush == CXY_Z_FINISH) mz_flush = MZ_FINISH;
    else if (flush != CXY_Z_NO_FLUSH) return CXY_Z_ARG_ERROR;

    uint8_t *out = (uint8_t *)out_buf;
    size_t out_written = 0;

    // Emit gzip header bytes first
    if (s->format == CXY_Z_GZIP && s->gz_state == CXY_GZ_HDR_FIXED) {
        size_t rem = 10u - s->gz_pos;
        size_t avail = out_cap - out_written;
        size_t take = rem < avail ? rem : avail;
        if (take > 0) {
            memcpy(out + out_written, s->gz_buf + s->gz_pos, take);
            s->gz_pos += take;
            out_written += take;
        }
        if (s->gz_pos < 10u) {
            if (produced) *produced = out_written;
            return out_written > 0 ? CXY_Z_OK : CXY_Z_BUF_ERROR;
        }
        s->gz_state = CXY_GZ_DATA;
    }

    // Emit gzip trailer bytes if deflate already completed
    if (s->format == CXY_Z_GZIP && s->gz_state == CXY_GZ_TRAILER) {
        size_t rem = 8u - s->gz_pos;
        size_t avail = out_cap - out_written;
        size_t take = rem < avail ? rem : avail;
        if (take > 0) {
            memcpy(out + out_written, s->gz_buf + s->gz_pos, take);
            s->gz_pos += take;
            out_written += take;
        }
        if (produced) *produced = out_written;
        if (s->gz_pos == 8u) {
            s->gz_state = CXY_GZ_DONE;
            s->finished = 1;
            return CXY_Z_DONE;
        }
        return out_written > 0 ? CXY_Z_OK : CXY_Z_BUF_ERROR;
    }

    // Feed miniz deflate (clamped to UINT32_MAX per step)
    const uint8_t *in_bytes = (const uint8_t *)in_buf;
    size_t step_in = in_len > 0x7FFFFFFFu ? 0x7FFFFFFFu : in_len;
    size_t step_out = (out_cap - out_written) > 0x7FFFFFFFu ? 0x7FFFFFFFu : (out_cap - out_written);

    s->mz.next_in = in_bytes;
    s->mz.avail_in = (unsigned int)step_in;
    s->mz.next_out = out + out_written;
    s->mz.avail_out = (unsigned int)step_out;

    int step_flush = (in_len > step_in) ? MZ_NO_FLUSH : mz_flush;
    int rc = mz_deflate(&s->mz, step_flush);
    size_t got_in = step_in - (size_t)s->mz.avail_in;
    size_t got_out = step_out - (size_t)s->mz.avail_out;
    out_written += got_out;

    if (s->format == CXY_Z_GZIP && got_in > 0) {
        s->gz_crc = (uint32_t)mz_crc32(s->gz_crc, in_bytes, got_in);
        s->gz_isize += (uint32_t)got_in;
    }
    if (consumed) *consumed = got_in;

    if (rc == MZ_STREAM_END) {
        if (s->format == CXY_Z_GZIP) {
            write_le32(s->gz_buf, s->gz_crc);
            write_le32(s->gz_buf + 4, s->gz_isize);
            s->gz_pos = 0;
            s->gz_state = CXY_GZ_TRAILER;
            size_t avail = out_cap - out_written;
            size_t take = 8u < avail ? 8u : avail;
            if (take > 0) {
                memcpy(out + out_written, s->gz_buf, take);
                s->gz_pos = take;
                out_written += take;
            }
            if (produced) *produced = out_written;
            if (s->gz_pos == 8u) {
                s->gz_state = CXY_GZ_DONE;
                s->finished = 1;
                return CXY_Z_DONE;
            }
            return CXY_Z_OK;
        }
        s->finished = 1;
        if (produced) *produced = out_written;
        return CXY_Z_DONE;
    }

    if (produced) *produced = out_written;
    return map_mz_error(rc);
}

static int gz_advance_after_flags(CxyZState *s) {
    if (s->gz_flags & GZ_FEXTRA) {
        s->gz_state = CXY_GZ_HDR_EXTRA_LEN;
        s->gz_pos = 0;
    } else if (s->gz_flags & GZ_FNAME) {
        s->gz_state = CXY_GZ_HDR_FNAME;
    } else if (s->gz_flags & GZ_FCOMMENT) {
        s->gz_state = CXY_GZ_HDR_FCOMMENT;
    } else if (s->gz_flags & GZ_FHCRC) {
        s->gz_state = CXY_GZ_HDR_FHCRC;
        s->gz_pos = 0;
    } else {
        s->gz_state = CXY_GZ_DATA;
    }
    return CXY_Z_OK;
}

static int gz_advance_after_extra(CxyZState *s) {
    if (s->gz_flags & GZ_FNAME) {
        s->gz_state = CXY_GZ_HDR_FNAME;
    } else if (s->gz_flags & GZ_FCOMMENT) {
        s->gz_state = CXY_GZ_HDR_FCOMMENT;
    } else if (s->gz_flags & GZ_FHCRC) {
        s->gz_state = CXY_GZ_HDR_FHCRC;
        s->gz_pos = 0;
    } else {
        s->gz_state = CXY_GZ_DATA;
    }
    return CXY_Z_OK;
}

static int gz_advance_after_fname(CxyZState *s) {
    if (s->gz_flags & GZ_FCOMMENT) {
        s->gz_state = CXY_GZ_HDR_FCOMMENT;
    } else if (s->gz_flags & GZ_FHCRC) {
        s->gz_state = CXY_GZ_HDR_FHCRC;
        s->gz_pos = 0;
    } else {
        s->gz_state = CXY_GZ_DATA;
    }
    return CXY_Z_OK;
}

static int gz_advance_after_fcomment(CxyZState *s) {
    if (s->gz_flags & GZ_FHCRC) {
        s->gz_state = CXY_GZ_HDR_FHCRC;
        s->gz_pos = 0;
    } else {
        s->gz_state = CXY_GZ_DATA;
    }
    return CXY_Z_OK;
}

int cxy_z_inflate(
    void *state_ptr,
    const void *in_buf,
    size_t in_len,
    void *out_buf,
    size_t out_cap,
    size_t *consumed,
    size_t *produced
) {
    if (consumed) *consumed = 0;
    if (produced) *produced = 0;
    if (!state_ptr || (in_len > 0 && !in_buf) || (out_cap > 0 && !out_buf)) {
        return CXY_Z_ARG_ERROR;
    }
    CxyZState *s = (CxyZState *)state_ptr;
    if (s->is_deflate) {
        return CXY_Z_ARG_ERROR;
    }

    const uint8_t *in_bytes = (const uint8_t *)in_buf;
    uint8_t *out = (uint8_t *)out_buf;
    size_t in_used = 0;
    size_t out_written = 0;

    if (s->format != CXY_Z_GZIP) {
        if (s->finished) {
            return in_len > 0 ? CXY_Z_FORMAT_ERROR : CXY_Z_DONE;
        }
        size_t step_in = in_len > 0x7FFFFFFFu ? 0x7FFFFFFFu : in_len;
        size_t step_out = out_cap > 0x7FFFFFFFu ? 0x7FFFFFFFu : out_cap;
        s->mz.next_in = in_bytes;
        s->mz.avail_in = (unsigned int)step_in;
        s->mz.next_out = out;
        s->mz.avail_out = (unsigned int)step_out;

        int rc = mz_inflate(&s->mz, MZ_NO_FLUSH);
        in_used = step_in - (size_t)s->mz.avail_in;
        out_written = step_out - (size_t)s->mz.avail_out;
        if (consumed) *consumed = in_used;
        if (produced) *produced = out_written;
        if (rc == MZ_STREAM_END) {
            s->finished = 1;
            return CXY_Z_DONE;
        }
        return map_mz_error(rc);
    }

    // Gzip inflate state machine (supports arbitrary 1-byte chunks & concatenated members)
    while (1) {
        if (s->gz_state == CXY_GZ_DONE) {
            if (in_used == in_len) {
                if (consumed) *consumed = in_used;
                if (produced) *produced = out_written;
                return CXY_Z_DONE;
            }
            // Start of a concatenated gzip member?
            if (in_bytes[in_used] != 0x1Fu) {
                if (consumed) *consumed = in_used;
                if (produced) *produced = out_written;
                return CXY_Z_FORMAT_ERROR;
            }
            if (mz_inflateReset(&s->mz) != MZ_OK) {
                return CXY_Z_DATA_ERROR;
            }
            s->finished = 0;
            s->gz_state = CXY_GZ_HDR_FIXED;
            s->gz_pos = 0;
            s->gz_hdr_crc = (uint32_t)mz_crc32(0, NULL, 0);
            s->gz_crc = (uint32_t)mz_crc32(0, NULL, 0);
            s->gz_isize = 0;
        }

        if (s->gz_state == CXY_GZ_HDR_FIXED) {
            while (s->gz_pos < 10u && in_used < in_len) {
                uint8_t b = in_bytes[in_used++];
                s->gz_buf[s->gz_pos++] = b;
                s->gz_hdr_crc = (uint32_t)mz_crc32(s->gz_hdr_crc, &b, 1);
            }
            if (s->gz_pos < 10u) {
                if (consumed) *consumed = in_used;
                if (produced) *produced = out_written;
                return in_used > 0 ? CXY_Z_OK : CXY_Z_BUF_ERROR;
            }
            if (s->gz_buf[0] != 0x1Fu || s->gz_buf[1] != 0x8Bu || s->gz_buf[2] != 0x08u) {
                if (consumed) *consumed = in_used;
                if (produced) *produced = out_written;
                return CXY_Z_FORMAT_ERROR;
            }
            s->gz_flags = s->gz_buf[3];
            if (s->gz_flags & GZ_FRESERVED) {
                if (consumed) *consumed = in_used;
                if (produced) *produced = out_written;
                return CXY_Z_FORMAT_ERROR;
            }
            gz_advance_after_flags(s);
            continue;
        }

        if (s->gz_state == CXY_GZ_HDR_EXTRA_LEN) {
            while (s->gz_pos < 2u && in_used < in_len) {
                uint8_t b = in_bytes[in_used++];
                s->gz_buf[s->gz_pos++] = b;
                s->gz_hdr_crc = (uint32_t)mz_crc32(s->gz_hdr_crc, &b, 1);
            }
            if (s->gz_pos < 2u) {
                if (consumed) *consumed = in_used;
                if (produced) *produced = out_written;
                return in_used > 0 ? CXY_Z_OK : CXY_Z_BUF_ERROR;
            }
            s->gz_extra_rem = (uint16_t)s->gz_buf[0] | ((uint16_t)s->gz_buf[1] << 8);
            s->gz_state = CXY_GZ_HDR_EXTRA;
            continue;
        }

        if (s->gz_state == CXY_GZ_HDR_EXTRA) {
            size_t avail = in_len - in_used;
            size_t skip = (size_t)s->gz_extra_rem < avail ? (size_t)s->gz_extra_rem : avail;
            if (skip > 0) {
                s->gz_hdr_crc = (uint32_t)mz_crc32(s->gz_hdr_crc, in_bytes + in_used, skip);
                in_used += skip;
                s->gz_extra_rem = (uint16_t)(s->gz_extra_rem - skip);
            }
            if (s->gz_extra_rem > 0) {
                if (consumed) *consumed = in_used;
                if (produced) *produced = out_written;
                return in_used > 0 ? CXY_Z_OK : CXY_Z_BUF_ERROR;
            }
            gz_advance_after_extra(s);
            continue;
        }

        if (s->gz_state == CXY_GZ_HDR_FNAME) {
            size_t avail = in_len - in_used;
            const uint8_t *start = in_bytes + in_used;
            const uint8_t *nul = avail > 0 ? (const uint8_t *)memchr(start, 0, avail) : NULL;
            if (nul) {
                size_t chunk = (size_t)(nul - start) + 1u;
                s->gz_hdr_crc = (uint32_t)mz_crc32(s->gz_hdr_crc, start, chunk);
                in_used += chunk;
                gz_advance_after_fname(s);
                continue;
            }
            if (avail > 0) {
                s->gz_hdr_crc = (uint32_t)mz_crc32(s->gz_hdr_crc, start, avail);
                in_used += avail;
            }
            if (consumed) *consumed = in_used;
            if (produced) *produced = out_written;
            return in_used > 0 ? CXY_Z_OK : CXY_Z_BUF_ERROR;
        }

        if (s->gz_state == CXY_GZ_HDR_FCOMMENT) {
            size_t avail = in_len - in_used;
            const uint8_t *start = in_bytes + in_used;
            const uint8_t *nul = avail > 0 ? (const uint8_t *)memchr(start, 0, avail) : NULL;
            if (nul) {
                size_t chunk = (size_t)(nul - start) + 1u;
                s->gz_hdr_crc = (uint32_t)mz_crc32(s->gz_hdr_crc, start, chunk);
                in_used += chunk;
                gz_advance_after_fcomment(s);
                continue;
            }
            if (avail > 0) {
                s->gz_hdr_crc = (uint32_t)mz_crc32(s->gz_hdr_crc, start, avail);
                in_used += avail;
            }
            if (consumed) *consumed = in_used;
            if (produced) *produced = out_written;
            return in_used > 0 ? CXY_Z_OK : CXY_Z_BUF_ERROR;
        }

        if (s->gz_state == CXY_GZ_HDR_FHCRC) {
            while (s->gz_pos < 2u && in_used < in_len) {
                s->gz_buf[s->gz_pos++] = in_bytes[in_used++];
            }
            if (s->gz_pos < 2u) {
                if (consumed) *consumed = in_used;
                if (produced) *produced = out_written;
                return in_used > 0 ? CXY_Z_OK : CXY_Z_BUF_ERROR;
            }
            uint16_t got_crc = (uint16_t)s->gz_buf[0] | ((uint16_t)s->gz_buf[1] << 8);
            uint16_t exp_crc = (uint16_t)(s->gz_hdr_crc & 0xFFFFu);
            if (got_crc != exp_crc) {
                if (consumed) *consumed = in_used;
                if (produced) *produced = out_written;
                return CXY_Z_CHECK_ERROR;
            }
            s->gz_state = CXY_GZ_DATA;
            continue;
        }

        if (s->gz_state == CXY_GZ_DATA) {
            size_t rem_in = in_len - in_used;
            size_t rem_out = out_cap - out_written;
            size_t step_in = rem_in > 0x7FFFFFFFu ? 0x7FFFFFFFu : rem_in;
            size_t step_out = rem_out > 0x7FFFFFFFu ? 0x7FFFFFFFu : rem_out;

            s->mz.next_in = in_bytes + in_used;
            s->mz.avail_in = (unsigned int)step_in;
            s->mz.next_out = out + out_written;
            s->mz.avail_out = (unsigned int)step_out;

            int rc = mz_inflate(&s->mz, MZ_NO_FLUSH);
            size_t got_in = step_in - (size_t)s->mz.avail_in;
            size_t got_out = step_out - (size_t)s->mz.avail_out;

            if (got_out > 0) {
                s->gz_crc = (uint32_t)mz_crc32(s->gz_crc, out + out_written, got_out);
                s->gz_isize += (uint32_t)got_out;
                out_written += got_out;
            }
            in_used += got_in;

            if (rc == MZ_STREAM_END) {
                s->gz_state = CXY_GZ_TRAILER;
                s->gz_pos = 0;
                continue;
            }
            if (consumed) *consumed = in_used;
            if (produced) *produced = out_written;
            if (rc == MZ_BUF_ERROR && (in_used > 0 || out_written > 0)) {
                return CXY_Z_OK;
            }
            return map_mz_error(rc);
        }

        if (s->gz_state == CXY_GZ_TRAILER) {
            while (s->gz_pos < 8u && in_used < in_len) {
                s->gz_buf[s->gz_pos++] = in_bytes[in_used++];
            }
            if (s->gz_pos < 8u) {
                if (consumed) *consumed = in_used;
                if (produced) *produced = out_written;
                return (in_used > 0 || out_written > 0) ? CXY_Z_OK : CXY_Z_BUF_ERROR;
            }
            uint32_t exp_crc = read_le32(s->gz_buf);
            uint32_t exp_isize = read_le32(s->gz_buf + 4);
            if (exp_crc != s->gz_crc || exp_isize != s->gz_isize) {
                if (consumed) *consumed = in_used;
                if (produced) *produced = out_written;
                return CXY_Z_CHECK_ERROR;
            }
            s->gz_state = CXY_GZ_DONE;
            s->finished = 1;
            continue;
        }
    }
}

void cxy_z_free(void *state_ptr) {
    if (!state_ptr) return;
    CxyZState *s = (CxyZState *)state_ptr;
    CxyZAlloc alloc = s->alloc;
    if (s->is_deflate) {
        mz_deflateEnd(&s->mz);
    } else {
        mz_inflateEnd(&s->mz);
    }
    alloc.free(alloc.ctx, s);
}

uint32_t cxy_z_crc32(uint32_t seed, const void *data, size_t len) {
    if (len == 0 || !data) {
        return seed;
    }
    return (uint32_t)mz_crc32(seed, (const unsigned char *)data, len);
}

uint32_t cxy_z_adler32(uint32_t seed, const void *data, size_t len) {
    if (len == 0 || !data) {
        return seed;
    }
    return (uint32_t)mz_adler32(seed, (const unsigned char *)data, len);
}

// ---- ZIP Archive Reader ----

void *cxy_zip_open_file(const char *path, const CxyZAlloc *alloc_in) {
    if (!path) return NULL;
    CxyZAlloc alloc = resolve_alloc(alloc_in);
    CxyZipHandle *h = (CxyZipHandle *)alloc.calloc(alloc.ctx, 1, sizeof(CxyZipHandle));
    if (!h) return NULL;
    h->alloc = alloc;
    h->zip.m_pAlloc = cxy_mz_alloc;
    h->zip.m_pFree = cxy_mz_free;
    h->zip.m_pRealloc = cxy_mz_realloc;
    h->zip.m_pAlloc_opaque = &h->alloc;
    if (!mz_zip_reader_init_file(&h->zip, path, 0)) {
        alloc.free(alloc.ctx, h);
        return NULL;
    }
    return h;
}

void *cxy_zip_open_mem(const void *data, size_t len, const CxyZAlloc *alloc_in) {
    if (!data || len == 0) return NULL;
    CxyZAlloc alloc = resolve_alloc(alloc_in);
    CxyZipHandle *h = (CxyZipHandle *)alloc.calloc(alloc.ctx, 1, sizeof(CxyZipHandle));
    if (!h) return NULL;
    h->alloc = alloc;
    h->zip.m_pAlloc = cxy_mz_alloc;
    h->zip.m_pFree = cxy_mz_free;
    h->zip.m_pRealloc = cxy_mz_realloc;
    h->zip.m_pAlloc_opaque = &h->alloc;
    if (!mz_zip_reader_init_mem(&h->zip, data, len, 0)) {
        alloc.free(alloc.ctx, h);
        return NULL;
    }
    return h;
}

void cxy_zip_close(void *zip_ptr) {
    if (!zip_ptr) return;
    CxyZipHandle *h = (CxyZipHandle *)zip_ptr;
    CxyZAlloc alloc = h->alloc;
    mz_zip_reader_end(&h->zip);
    alloc.free(alloc.ctx, h);
}

uint32_t cxy_zip_entry_count(void *zip_ptr) {
    if (!zip_ptr) return 0;
    CxyZipHandle *h = (CxyZipHandle *)zip_ptr;
    return (uint32_t)mz_zip_reader_get_num_files(&h->zip);
}

int cxy_zip_entry_info(
    void *zip_ptr,
    uint32_t index,
    char *name_buf,
    size_t name_cap,
    size_t *out_name_len,
    uint64_t *out_uncomp_size,
    uint64_t *out_comp_size,
    int *out_is_dir
) {
    if (!zip_ptr) return CXY_Z_ARG_ERROR;
    CxyZipHandle *h = (CxyZipHandle *)zip_ptr;
    mz_zip_archive_file_stat st;
    if (!mz_zip_reader_file_stat(&h->zip, index, &st)) {
        return CXY_Z_DATA_ERROR;
    }
    size_t nlen = strlen(st.m_filename);
    if (out_name_len) *out_name_len = nlen;
    if (name_buf && name_cap > 0) {
        size_t copy = nlen < (name_cap - 1) ? nlen : (name_cap - 1);
        memcpy(name_buf, st.m_filename, copy);
        name_buf[copy] = '\0';
    }
    if (out_uncomp_size) *out_uncomp_size = (uint64_t)st.m_uncomp_size;
    if (out_comp_size) *out_comp_size = (uint64_t)st.m_comp_size;
    if (out_is_dir) *out_is_dir = st.m_is_directory ? 1 : 0;
    return CXY_Z_OK;
}

typedef struct {
    CxyZipWriteCb cb;
    void *user_data;
    int failed;
} CxyZipCbCtx;

static size_t zip_write_trampoline(void *opaque, mz_uint64 file_ofs, const void *buf, size_t n) {
    (void)file_ofs;
    CxyZipCbCtx *ctx = (CxyZipCbCtx *)opaque;
    if (ctx->failed) return 0;
    if (n == 0) return 0;
    if (ctx->cb(ctx->user_data, buf, n) != 0) {
        ctx->failed = 1;
        return 0;
    }
    return n;
}

int cxy_zip_extract_cb(void *zip_ptr, uint32_t index, CxyZipWriteCb cb, void *user_data) {
    if (!zip_ptr || !cb) return CXY_Z_ARG_ERROR;
    CxyZipHandle *h = (CxyZipHandle *)zip_ptr;
    CxyZipCbCtx ctx = { cb, user_data, 0 };
    mz_bool ok = mz_zip_reader_extract_to_callback(
        &h->zip,
        index,
        zip_write_trampoline,
        &ctx,
        0
    );
    if (ctx.failed) return CXY_Z_BUF_ERROR;
    return ok ? CXY_Z_OK : CXY_Z_DATA_ERROR;
}
