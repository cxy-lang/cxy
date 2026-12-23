#include <fcntl.h>
#include <pthread.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <unistd.h>

#define CORO_TRACE_FLUSH_INTERVAL 64

static FILE *g_coro_trace_file = NULL;
static bool g_coro_trace_closed = false;
static unsigned g_coro_trace_pending = 0;
static pthread_mutex_t g_coro_trace_mtx = PTHREAD_MUTEX_INITIALIZER;

static void close_coro_trace(void) {
    pthread_mutex_lock(&g_coro_trace_mtx);
    __atomic_store_n(&g_coro_trace_closed, true, __ATOMIC_RELEASE);
    if (g_coro_trace_file != NULL && g_coro_trace_file != stdout && g_coro_trace_file != stderr) {
        fflush(g_coro_trace_file);
        fclose(g_coro_trace_file);
    }
    g_coro_trace_file = NULL;
    g_coro_trace_pending = 0;
    pthread_mutex_unlock(&g_coro_trace_mtx);
}

static const char *get_trace_dir(void) {
    const char *dir = getenv("XDG_RUNTIME_DIR");
    if (dir != NULL && dir[0] != '\0')
        return dir;
    dir = getenv("TMPDIR");
    if (dir != NULL && dir[0] != '\0')
        return dir;
    return "/tmp";
}

static FILE *get_coro_trace_file_locked(void) {
    if (g_coro_trace_file != NULL)
        return g_coro_trace_file;

    const char *dir = get_trace_dir();
    size_t dir_len = strlen(dir);
    while (dir_len > 1 && dir[dir_len - 1] == '/')
        dir_len--;

    char path[512];
    int n = snprintf(path, sizeof(path), "%.*s/cxy-app-trace-%d.log", (int)dir_len, dir, (int)getpid());
    if (n > 0 && (size_t)n < sizeof(path)) {
        int flags = O_WRONLY | O_CREAT | O_APPEND | O_NOFOLLOW;
#ifdef O_CLOEXEC
        flags |= O_CLOEXEC;
#endif
        int fd = open(path, flags, 0600);
        if (fd >= 0) {
            struct stat st;
            if (fstat(fd, &st) == 0 && S_ISREG(st.st_mode) && st.st_uid == getuid()) {
                FILE *f = fdopen(fd, "a");
                if (f != NULL) {
                    g_coro_trace_file = f;
                    atexit(close_coro_trace);
                    return g_coro_trace_file;
                }
            }
            close(fd);
        }
    }

    g_coro_trace_file = stderr;
    return g_coro_trace_file;
}

static bool should_flush_tag(const char *tag, const void *coro_ptr) {
    if (coro_ptr == NULL)
        return true;
    if (tag == NULL)
        return false;
    return strcmp(tag, "panic") == 0 ||
           strcmp(tag, "fatal") == 0 ||
           strcmp(tag, "error") == 0 ||
           strcmp(tag, "flush") == 0;
}

void __trace_coro_custom(
    const char *tag,
    const char *path,
    uint64_t line,
    const char *coro_name,
    int32_t coro_id,
    int32_t sched_id,
    void *coro_ptr,
    const char *origin_file,
    uint64_t origin_line,
    uint64_t tid
) {
    if (__atomic_load_n(&g_coro_trace_closed, __ATOMIC_ACQUIRE))
        return;

    struct timeval tv;
    gettimeofday(&tv, NULL);

    char buf[512];
    int n;
    if (coro_ptr != NULL) {
        const char *name = coro_name ? coro_name : "anon";
        n = snprintf(buf, sizeof(buf),
                     "[%ld.%06ld] [tid=%llu] [sched=%d] coro(%-7.7s: '%s' id=%d ptr=%p origin=%s:%llu) @ %s:%llu\n",
                     (long)tv.tv_sec, (long)tv.tv_usec,
                     (unsigned long long)tid,
                     sched_id,
                     tag ? tag : "event",
                     name,
                     coro_id,
                     coro_ptr,
                     origin_file ? origin_file : "unknown",
                     (unsigned long long)origin_line,
                     path ? path : "unknown",
                     (unsigned long long)line);
    } else {
        n = snprintf(buf, sizeof(buf),
                     "[%ld.%06ld] coro(%-7.7s: (null)) @ %s:%llu\n",
                     (long)tv.tv_sec, (long)tv.tv_usec,
                     tag ? tag : "event",
                     path ? path : "unknown",
                     (unsigned long long)line);
    }
    if (n <= 0)
        return;
    size_t len = (size_t)n;
    if (len >= sizeof(buf)) {
        len = sizeof(buf) - 1;
        buf[len - 1] = '\n';
    }

    bool force_flush = should_flush_tag(tag, coro_ptr);

    pthread_mutex_lock(&g_coro_trace_mtx);
    if (__atomic_load_n(&g_coro_trace_closed, __ATOMIC_RELAXED)) {
        pthread_mutex_unlock(&g_coro_trace_mtx);
        return;
    }
    FILE *f = get_coro_trace_file_locked();
    (void)fwrite(buf, 1, len, f);
    if (force_flush || ++g_coro_trace_pending >= CORO_TRACE_FLUSH_INTERVAL) {
        fflush(f);
        g_coro_trace_pending = 0;
    }
    pthread_mutex_unlock(&g_coro_trace_mtx);
}
