//
// Created by Carter Mbotho on 2024-09-10.
//

#include <fcntl.h>
#include <inttypes.h>
#include <pthread.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>

static pthread_mutex_t g_mem_trace_mtx = PTHREAD_MUTEX_INITIALIZER;
static FILE *g_mem_trace_output = NULL;
static bool g_mem_trace_closed = false;

static void close_mem_trace(void)
{
    pthread_mutex_lock(&g_mem_trace_mtx);
    g_mem_trace_closed = true;
    if (g_mem_trace_output != NULL) {
        fflush(g_mem_trace_output);
        fclose(g_mem_trace_output);
        g_mem_trace_output = NULL;
    }
    pthread_mutex_unlock(&g_mem_trace_mtx);
}

static FILE *open_mem_trace_locked(void)
{
    if (g_mem_trace_output != NULL)
        return g_mem_trace_output;

    int flags = O_WRONLY | O_CREAT | O_TRUNC | O_NOFOLLOW;
#ifdef O_CLOEXEC
    flags |= O_CLOEXEC;
#endif
    int fd = open(".mem-trace", flags, 0600);
    if (fd < 0) {
        perror("opening file for tracing failed");
        return NULL;
    }

    struct stat st;
    if (fstat(fd, &st) != 0 || !S_ISREG(st.st_mode) || st.st_uid != getuid()) {
        close(fd);
        fprintf(stderr, "opening file for tracing failed: unsafe target\n");
        return NULL;
    }

    FILE *f = fdopen(fd, "w");
    if (f == NULL) {
        close(fd);
        perror("opening file for tracing failed");
        return NULL;
    }

    g_mem_trace_output = f;
    atexit(close_mem_trace);
    return f;
}

// Matches TRACE_MEMORY(sptr ptr, const char *op, const char *path, uint64_t line) in mm_trace.h
void __trace_memory_custom(void *ptr,
                           const char *op,
                           const char *path,
                           uint64_t line)
{
    pthread_mutex_lock(&g_mem_trace_mtx);
    if (g_mem_trace_closed) {
        pthread_mutex_unlock(&g_mem_trace_mtx);
        return;
    }

    FILE *output = open_mem_trace_locked();
    if (output == NULL) {
        pthread_mutex_unlock(&g_mem_trace_mtx);
        abort();
    }

    if (ptr != NULL) {
        fprintf(output,
                " mem(%-5.5s: %p) @ %s:%" PRIu64 "\n",
                op ? op : "?",
                ptr,
                path ? path : "<unknown>",
                line);
    }
    else {
        fflush(output);
    }
    pthread_mutex_unlock(&g_mem_trace_mtx);
}
