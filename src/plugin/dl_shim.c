#include <dlfcn.h>
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <unistd.h>

#if defined(__APPLE__)
#include <mach-o/dyld.h>
#define CXY_RT_LIB_NAME "libcxy-rt.dylib"
#else
#define CXY_RT_LIB_NAME "libcxy-rt.so"
#endif

int cxy_exe_path(char *buf, size_t cap) {
    if (buf == NULL || cap == 0)
        return 0;
    char exeRaw[PATH_MAX];
    char exeReal[PATH_MAX];
    const char *exePath = NULL;
#if defined(__APPLE__)
    uint32_t exeSize = (uint32_t)sizeof(exeRaw);
    if (_NSGetExecutablePath(exeRaw, &exeSize) == 0) {
        exePath = realpath(exeRaw, exeReal) ? exeReal : exeRaw;
    }
#else
    ssize_t n = readlink("/proc/self/exe", exeRaw, sizeof(exeRaw) - 1);
    if (n > 0) {
        exeRaw[n] = '\0';
        exePath = realpath(exeRaw, exeReal) ? exeReal : exeRaw;
    }
#endif
    if (exePath == NULL)
        return 0;
    size_t len = strlen(exePath);
    if (len == 0 || len >= cap)
        return 0;
    memcpy(buf, exePath, len + 1);
    return (int)len;
}

int cxy_exe_dir(char *buf, size_t cap) {
    if (buf == NULL || cap == 0)
        return 0;
    char exeRaw[PATH_MAX];
    char exeReal[PATH_MAX];
    const char *exePath = NULL;
#if defined(__APPLE__)
    uint32_t exeSize = (uint32_t)sizeof(exeRaw);
    if (_NSGetExecutablePath(exeRaw, &exeSize) == 0) {
        exePath = realpath(exeRaw, exeReal) ? exeReal : exeRaw;
    }
#else
    ssize_t n = readlink("/proc/self/exe", exeRaw, sizeof(exeRaw) - 1);
    if (n > 0) {
        exeRaw[n] = '\0';
        exePath = realpath(exeRaw, exeReal) ? exeReal : exeRaw;
    }
#endif
    if (exePath == NULL)
        return 0;
    const char *slash = strrchr(exePath, '/');
    if (slash == NULL)
        return 0;
    size_t dirLen = (size_t)(slash - exePath);
    if (dirLen == 0) {
        if (cap < 2) return 0;
        buf[0] = '/';
        buf[1] = '\0';
        return 1;
    }
    if (dirLen >= cap)
        return 0;
    memcpy(buf, exePath, dirLen);
    buf[dirLen] = '\0';
    return (int)dirLen;
}

static void *cxy_rt_fallback_handle = NULL;

static void cxy_ensure_shared_rt(const char *pluginPath) {
    /* If the host executable already linked libcxy-rt or libcxy-rt-trace,
     * its symbols are already in the process global namespace. */
    if (dlsym(RTLD_DEFAULT, "__cxy_rt_version") != NULL)
        return;
    if (cxy_rt_fallback_handle != NULL)
        return;

    char buf[1024];
    /* 1. Try <pluginDir>/../libcxy-rt.{dylib,so} and <pluginDir>/libcxy-rt.{dylib,so} */
    if (pluginPath != NULL) {
        const char *slash = strrchr(pluginPath, '/');
        if (slash != NULL) {
            size_t dirLen = (size_t)(slash - pluginPath);
            if (dirLen > 0 && dirLen + 64 < sizeof(buf)) {
                snprintf(buf, sizeof(buf), "%.*s/../%s", (int)dirLen, pluginPath, CXY_RT_LIB_NAME);
                cxy_rt_fallback_handle = dlopen(buf, RTLD_NOW | RTLD_GLOBAL);
                if (cxy_rt_fallback_handle != NULL)
                    return;
                snprintf(buf, sizeof(buf), "%.*s/%s", (int)dirLen, pluginPath, CXY_RT_LIB_NAME);
                cxy_rt_fallback_handle = dlopen(buf, RTLD_NOW | RTLD_GLOBAL);
                if (cxy_rt_fallback_handle != NULL)
                    return;
            }
        }
    }

    /* 2. Next to the running `cxy` binary (`<exeDir>/libcxy-rt.*` and `<exeDir>/../lib/libcxy-rt.*`) */
    {
        char exeDir[PATH_MAX];
        int dirLen = cxy_exe_dir(exeDir, sizeof(exeDir));
        if (dirLen > 0 && (size_t)dirLen + 64 < sizeof(buf)) {
            snprintf(buf, sizeof(buf), "%s/%s", exeDir, CXY_RT_LIB_NAME);
            cxy_rt_fallback_handle = dlopen(buf, RTLD_NOW | RTLD_GLOBAL);
            if (cxy_rt_fallback_handle != NULL)
                return;
            snprintf(buf, sizeof(buf), "%s/../lib/%s", exeDir, CXY_RT_LIB_NAME);
            cxy_rt_fallback_handle = dlopen(buf, RTLD_NOW | RTLD_GLOBAL);
            if (cxy_rt_fallback_handle != NULL)
                return;
        }
    }

    /* 3. $CXY_RT_LIB_DIR */
    const char *envDir = getenv("CXY_RT_LIB_DIR");
    if (envDir != NULL && envDir[0] != '\0') {
        snprintf(buf, sizeof(buf), "%s/%s", envDir, CXY_RT_LIB_NAME);
        cxy_rt_fallback_handle = dlopen(buf, RTLD_NOW | RTLD_GLOBAL);
        if (cxy_rt_fallback_handle != NULL)
            return;
    }

    /* 3. .cxy/build */
    snprintf(buf, sizeof(buf), ".cxy/build/%s", CXY_RT_LIB_NAME);
    cxy_rt_fallback_handle = dlopen(buf, RTLD_NOW | RTLD_GLOBAL);
    if (cxy_rt_fallback_handle != NULL)
        return;

    /* 4. $CXY_ROOT/lib */
    const char *rootDir = getenv("CXY_ROOT");
    if (rootDir != NULL && rootDir[0] != '\0') {
        snprintf(buf, sizeof(buf), "%s/lib/%s", rootDir, CXY_RT_LIB_NAME);
        cxy_rt_fallback_handle = dlopen(buf, RTLD_NOW | RTLD_GLOBAL);
        if (cxy_rt_fallback_handle != NULL)
            return;
    }

    /* 5. $HOME/.cxy/lib */
    const char *homeDir = getenv("HOME");
    if (homeDir != NULL && homeDir[0] != '\0') {
        snprintf(buf, sizeof(buf), "%s/.cxy/lib/%s", homeDir, CXY_RT_LIB_NAME);
        cxy_rt_fallback_handle = dlopen(buf, RTLD_NOW | RTLD_GLOBAL);
        if (cxy_rt_fallback_handle != NULL)
            return;
    }

    /* 6. Default dynamic loader search path */
    cxy_rt_fallback_handle = dlopen(CXY_RT_LIB_NAME, RTLD_NOW | RTLD_GLOBAL);
}

void *cxy_dl_open(const char *path) {
    cxy_ensure_shared_rt(path);
#ifdef RTLD_NODELETE
    return dlopen(path, RTLD_LAZY | RTLD_LOCAL | RTLD_NODELETE);
#else
    return dlopen(path, RTLD_LAZY | RTLD_LOCAL);
#endif
}

void *cxy_dl_sym(void *handle, const char *symbol) {
    return dlsym(handle, symbol);
}

int cxy_dl_close(void *handle) {
    return handle ? dlclose(handle) : 0;
}

const char *cxy_dl_error(void) {
    const char *err = dlerror();
    return err ? err : "";
}

uint32_t cxy_dl_call_version(void *fn) {
    typedef uint32_t (*version_fn)(void);
    return ((version_fn)fn)();
}

bool cxy_dl_call_init(void *fn, const void *host) {
    typedef bool (*init_fn)(const void *);
    return ((init_fn)fn)(host);
}

bool cxy_dl_call_action(void *fn, const void *ctx, void *userData) {
    typedef bool (*action_fn)(const void *, void *);
    return ((action_fn)fn)(ctx, userData);
}
