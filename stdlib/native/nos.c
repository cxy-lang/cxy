//
// Created by Carter Mbotho on 2024-10-30.
//

#if defined(__linux__) && !defined(_GNU_SOURCE)
#define _GNU_SOURCE
#endif

#include "nos.h"
#include <sys/stat.h>
#include <sys/resource.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <termios.h>
#include <signal.h>
#include <stdbool.h>
#include <errno.h>
#include <pthread.h>
#include <sys/wait.h>
#include <time.h>
#if __APPLE__
#include <crt_externs.h>
#include <libproc.h>
#include <sys/proc_info.h>
#elif __linux__
#include <sys/syscall.h>
#endif

int fs_stat(const char *path, struct stat *st) { return stat(path, st); }
int fs_lstat(const char *path, struct stat *st) { return lstat(path, st); }
int fs_fstat(int fd, struct stat *st) { return fstat(fd, st); }

Dirent *nos_readdir(DIR *dir) {
    return (Dirent *)readdir(dir);
}

static pthread_mutex_t g_prompt_mu = PTHREAD_MUTEX_INITIALIZER;
static volatile sig_atomic_t g_term_needs_restore = 0;
static volatile sig_atomic_t g_term_fd = -1;
static volatile sig_atomic_t g_term_out_fd = -1;
static struct termios g_orig_termios;

static void nos_term_sig_handler(int sig)
{
    int saved_errno = errno;
    if (g_term_needs_restore && g_term_fd >= 0) {
        tcsetattr((int)g_term_fd, TCSANOW, &g_orig_termios);
        int wfd = (g_term_out_fd >= 0) ? (int)g_term_out_fd : STDERR_FILENO;
        (void)write(wfd, "\n", 1);
        g_term_needs_restore = 0;
    }
    signal(sig, SIG_DFL);
    errno = saved_errno;
    raise(sig);
}

int nos_read_prompt(const char *prompt, char *buf, size_t buf_len, int echo)
{
    if (buf == NULL || buf_len == 0)
        return -1;
    buf[0] = '\0';

    pthread_mutex_lock(&g_prompt_mu);

    if (!isatty(STDIN_FILENO)) {
        // Non-interactive (pipes/CI): read one line from stdin without prompt
        if (fgets(buf, (int)buf_len, stdin) == NULL) {
            pthread_mutex_unlock(&g_prompt_mu);
            return -1;
        }
        size_t len = strlen(buf);
        // If line exceeded buf_len - 1 without reaching newline, drain the remainder
        if (len == buf_len - 1 && buf[len - 1] != '\n') {
            int ch;
            while ((ch = fgetc(stdin)) != EOF && ch != '\n') {
            }
        }
        while (len > 0 && (buf[len - 1] == '\n' || buf[len - 1] == '\r')) {
            buf[--len] = '\0';
        }
        pthread_mutex_unlock(&g_prompt_mu);
        return (int)len;
    }

    // Stdin is a terminal: write prompt to stderr (or /dev/tty)
    int out_fd = STDERR_FILENO;
    int dev_tty = open("/dev/tty", O_WRONLY);
    if (dev_tty >= 0) {
        out_fd = dev_tty;
    }

    if (prompt && prompt[0] != '\0') {
        (void)write(out_fd, prompt, strlen(prompt));
    }

    struct termios old_term, new_term;
    struct sigaction sa_new, sa_old_int, sa_old_term, sa_old_hup, sa_old_quit;
    memset(&sa_old_int, 0, sizeof(sa_old_int));
    memset(&sa_old_term, 0, sizeof(sa_old_term));
    memset(&sa_old_hup, 0, sizeof(sa_old_hup));
    memset(&sa_old_quit, 0, sizeof(sa_old_quit));
    bool termsaved = false;
    bool int_saved = false, term_saved = false, hup_saved = false, quit_saved = false;

    if (!echo) {
        if (tcgetattr(STDIN_FILENO, &old_term) == 0) {
            g_orig_termios = old_term;
            g_term_fd = STDIN_FILENO;
            g_term_out_fd = out_fd;
            g_term_needs_restore = 1;
            termsaved = true;

            memset(&sa_new, 0, sizeof(sa_new));
            sa_new.sa_handler = nos_term_sig_handler;
            sigemptyset(&sa_new.sa_mask);

            int_saved = (sigaction(SIGINT, &sa_new, &sa_old_int) == 0);
            term_saved = (sigaction(SIGTERM, &sa_new, &sa_old_term) == 0);
            hup_saved = (sigaction(SIGHUP, &sa_new, &sa_old_hup) == 0);
            quit_saved = (sigaction(SIGQUIT, &sa_new, &sa_old_quit) == 0);

            new_term = old_term;
            new_term.c_lflag &= ~(tcflag_t)(ECHO | ECHOE | ECHOK | ECHONL);
            new_term.c_lflag |= ICANON;
            tcsetattr(STDIN_FILENO, TCSANOW, &new_term);
        }
    }

    size_t pos = 0;
    char c = 0;
    int read_res = 0;
    bool hit_eol = false;
    while (pos + 1 < buf_len) {
        ssize_t n = read(STDIN_FILENO, &c, 1);
        if (n < 0) {
            if (errno == EINTR)
                continue;
            read_res = -1;
            break;
        }
        if (n == 0) {
            read_res = (pos > 0) ? 0 : -1;
            hit_eol = true;
            break;
        }
        if (c == '\n' || c == '\r') {
            hit_eol = true;
            break;
        }
        buf[pos++] = c;
    }
    buf[pos] = '\0';

    // Drain any unread trailing bytes up to newline/EOF when buffer filled
    if (read_res == 0 && !hit_eol) {
        for (;;) {
            ssize_t n = read(STDIN_FILENO, &c, 1);
            if (n < 0) {
                if (errno == EINTR)
                    continue;
                break;
            }
            if (n == 0 || c == '\n' || c == '\r')
                break;
        }
    }

    if (!echo && termsaved) {
        tcsetattr(STDIN_FILENO, TCSANOW, &old_term);
        g_term_needs_restore = 0;
        g_term_fd = -1;
        g_term_out_fd = -1;
        if (int_saved) sigaction(SIGINT, &sa_old_int, NULL);
        if (term_saved) sigaction(SIGTERM, &sa_old_term, NULL);
        if (hup_saved) sigaction(SIGHUP, &sa_old_hup, NULL);
        if (quit_saved) sigaction(SIGQUIT, &sa_old_quit, NULL);
        (void)write(out_fd, "\n", 1);
    }

    if (dev_tty >= 0) {
        close(dev_tty);
    }

    pthread_mutex_unlock(&g_prompt_mu);
    return (read_res < 0) ? -1 : (int)pos;
}

#define NOS_CLOSE_FALLBACK_MAX 1048576

#if defined(__linux__) && defined(SYS_getdents64)
struct nos_linux_dirent64 {
    uint64_t d_ino;
    int64_t d_off;
    unsigned short d_reclen;
    unsigned char d_type;
    char d_name[];
};

static int nos_parse_nonneg_int(const char *s) {
    if (s == NULL || s[0] < '0' || s[0] > '9')
        return -1;
    long val = 0;
    for (const char *p = s; *p != '\0'; p++) {
        if (*p < '0' || *p > '9')
            return -1;
        if (val > 100000000L)
            return -1;
        val = val * 10 + (*p - '0');
    }
    return (int)val;
}
#endif

void nos_close_from(int low) {
    if (low < 0)
        low = 0;
#if defined(__linux__) && defined(SYS_close_range)
    if (syscall(SYS_close_range, (unsigned)low, ~0U, 0) == 0)
        return;
#endif
#if defined(__linux__) && defined(SYS_getdents64)
    {
        int dir_fd = open("/proc/self/fd", O_RDONLY | O_DIRECTORY);
        if (dir_fd >= 0) {
            char buf[2048];
            for (;;) {
                int closed_any = 0;
                if (lseek(dir_fd, 0, SEEK_SET) < 0)
                    break;
                for (;;) {
                    long nread = syscall(SYS_getdents64, dir_fd, buf, sizeof(buf));
                    if (nread <= 0)
                        break;
                    for (long bpos = 0; bpos < nread;) {
                        struct nos_linux_dirent64 *d = (struct nos_linux_dirent64 *)(buf + bpos);
                        if (d->d_reclen == 0)
                            break;
                        int fd = nos_parse_nonneg_int(d->d_name);
                        if (fd >= low && fd != dir_fd) {
                            close(fd);
                            closed_any = 1;
                        }
                        bpos += d->d_reclen;
                    }
                }
                if (!closed_any)
                    break;
            }
            close(dir_fd);
            return;
        }
    }
#elif defined(__APPLE__)
    // Small stack buffer (2 KiB) so coroutine stacks cannot overflow after fork.
    // Loop closing each batch >= low until all open fds fit in one call.
    for (;;) {
        struct proc_fdinfo fds[256];
        int bytes = proc_pidinfo(getpid(), PROC_PIDLISTFDS, 0, fds, (int)sizeof(fds));
        if (bytes <= 0)
            break;
        int count = bytes / (int)PROC_PIDLISTFD_SIZE;
        int closed_any = 0;
        for (int i = 0; i < count; i++) {
            if (fds[i].proc_fd >= low) {
                close(fds[i].proc_fd);
                closed_any = 1;
            }
        }
        if (bytes < (int)sizeof(fds))
            return;
        if (!closed_any)
            break;
    }
#endif
    long max = -1;
    struct rlimit rl;
    if (getrlimit(RLIMIT_NOFILE, &rl) == 0 && rl.rlim_cur != RLIM_INFINITY && rl.rlim_cur > 0) {
        max = (rl.rlim_cur > (rlim_t)NOS_CLOSE_FALLBACK_MAX)
                  ? NOS_CLOSE_FALLBACK_MAX
                  : (long)rl.rlim_cur;
    }
    if (max < 0) {
        max = sysconf(_SC_OPEN_MAX);
        if (max < 0 || max > NOS_CLOSE_FALLBACK_MAX)
            max = NOS_CLOSE_FALLBACK_MAX;
    }
    for (int fd = low; fd < max; fd++)
        close(fd);
}

// The self-pipe `nos_signal_fd` hands out: [read, write], -1 until first used.
static pthread_mutex_t nos_signal_mu = PTHREAD_MUTEX_INITIALIZER;
static int nos_signal_pipe[2] = {-1, -1};

static void nos_on_signal(int sig) {
    // Only async-signal-safe calls here: one write, errno kept for the interrupted code.
    int saved = errno;
    int wfd = __atomic_load_n(&nos_signal_pipe[1], __ATOMIC_ACQUIRE);
    if (wfd >= 0) {
        unsigned char byte = (unsigned char)sig;
        ssize_t written = write(wfd, &byte, 1);
        (void)written;
    }
    errno = saved;
}

int nos_signal_fd(const int *signals, int count) {
    if (count < 0 || (count > 0 && signals == NULL)) {
        errno = EINVAL;
        return -1;
    }

    pthread_mutex_lock(&nos_signal_mu);
    int rfd = __atomic_load_n(&nos_signal_pipe[0], __ATOMIC_ACQUIRE);
    if (rfd < 0) {
        int fds[2] = {-1, -1};
#if defined(__linux__)
        if (pipe2(fds, O_NONBLOCK | O_CLOEXEC) != 0) {
            int err = errno;
            pthread_mutex_unlock(&nos_signal_mu);
            errno = err;
            return -1;
        }
#else
        if (pipe(fds) != 0) {
            int err = errno;
            pthread_mutex_unlock(&nos_signal_mu);
            errno = err;
            return -1;
        }
        for (int i = 0; i < 2; i++) {
            int fl = fcntl(fds[i], F_GETFL, 0);
            if (fl < 0 ||
                fcntl(fds[i], F_SETFL, fl | O_NONBLOCK) != 0 ||
                fcntl(fds[i], F_SETFD, FD_CLOEXEC) != 0) {
                int err = errno;
                close(fds[0]);
                close(fds[1]);
                pthread_mutex_unlock(&nos_signal_mu);
                errno = err;
                return -1;
            }
        }
#endif
        // Publish write end before read end so any signal arriving immediately can write.
        __atomic_store_n(&nos_signal_pipe[1], fds[1], __ATOMIC_RELEASE);
        __atomic_store_n(&nos_signal_pipe[0], fds[0], __ATOMIC_RELEASE);
        rfd = fds[0];
    }

    struct sigaction action;
    memset(&action, 0, sizeof(action));
    action.sa_handler = nos_on_signal;
    sigemptyset(&action.sa_mask);
    action.sa_flags = SA_RESTART;
    for (int i = 0; i < count; i++) {
        if (sigaction(signals[i], &action, NULL) != 0) {
            int err = errno;
            pthread_mutex_unlock(&nos_signal_mu);
            errno = err;
            return -1;
        }
    }
    pthread_mutex_unlock(&nos_signal_mu);
    return rfd;
}

static char **nos_get_environ(void) {
#if defined(__APPLE__)
    char ***envp_ptr = _NSGetEnviron();
    return envp_ptr ? *envp_ptr : NULL;
#else
    extern char **environ;
    return environ;
#endif
}

static size_t nos_env_key_len(const char *entry) {
    const char *eq = strchr(entry, '=');
    return eq ? (size_t)(eq - entry) : strlen(entry);
}

char **nos_build_envp(const char *const *keys, const char *const *vals, size_t count) {
    char **base = nos_get_environ();
    size_t base_count = 0;
    if (base != NULL) {
        while (base[base_count] != NULL)
            base_count++;
    }

    size_t cap = base_count + count + 1;
    char **envp = (char **)calloc(cap, sizeof(char *));
    if (envp == NULL) {
        errno = ENOMEM;
        return NULL;
    }

    size_t out = 0;
    // Copy inherited entries not overridden by `keys`
    for (size_t i = 0; i < base_count; i++) {
        size_t klen = nos_env_key_len(base[i]);
        bool overridden = false;
        for (size_t j = 0; j < count; j++) {
            if (keys[j] != NULL && strlen(keys[j]) == klen &&
                memcmp(base[i], keys[j], klen) == 0) {
                overridden = true;
                break;
            }
        }
        if (!overridden) {
            char *dup = strdup(base[i]);
            if (dup == NULL) {
                nos_free_envp(envp);
                errno = ENOMEM;
                return NULL;
            }
            envp[out++] = dup;
        }
    }

    // Append overrides (last duplicate key wins, matching sequential setenv(..., 1))
    for (size_t j = 0; j < count; j++) {
        if (keys[j] == NULL || keys[j][0] == '\0' || strchr(keys[j], '=') != NULL)
            continue;
        size_t klen = strlen(keys[j]);
        bool superseded = false;
        for (size_t k = j + 1; k < count; k++) {
            if (keys[k] != NULL && strlen(keys[k]) == klen &&
                memcmp(keys[j], keys[k], klen) == 0) {
                superseded = true;
                break;
            }
        }
        if (superseded)
            continue;
        const char *val = (vals != NULL && vals[j] != NULL) ? vals[j] : "";
        size_t vlen = strlen(val);
        char *entry = (char *)malloc(klen + 1 + vlen + 1);
        if (entry == NULL) {
            nos_free_envp(envp);
            errno = ENOMEM;
            return NULL;
        }
        memcpy(entry, keys[j], klen);
        entry[klen] = '=';
        memcpy(entry + klen + 1, val, vlen + 1);
        envp[out++] = entry;
    }

    envp[out] = NULL;
    return envp;
}

void nos_free_envp(char **envp) {
    if (envp == NULL)
        return;
    for (size_t i = 0; envp[i] != NULL; i++) {
        free(envp[i]);
    }
    free(envp);
}

static const char *nos_find_path(char *const envp[]) {
    if (envp == NULL)
        return "/usr/local/bin:/usr/bin:/bin";
    for (size_t i = 0; envp[i] != NULL; i++) {
        if (envp[i][0] == 'P' && envp[i][1] == 'A' &&
            envp[i][2] == 'T' && envp[i][3] == 'H' && envp[i][4] == '=') {
            return envp[i] + 5;
        }
    }
    return "/usr/local/bin:/usr/bin:/bin";
}

int nos_execve_path(const char *cmd, char *const argv[], char *const envp[]) {
    if (cmd == NULL || cmd[0] == '\0') {
        errno = ENOENT;
        return -1;
    }

    char *const *actual_envp = (envp != NULL) ? envp : (char *const *)nos_get_environ();

    // Direct path containing '/'
    for (const char *p = cmd; *p != '\0'; p++) {
        if (*p == '/') {
            execve(cmd, argv, actual_envp);
            return -1;
        }
    }

    const char *path = nos_find_path(actual_envp);
    size_t cmd_len = 0;
    while (cmd[cmd_len] != '\0')
        cmd_len++;

    char candidate[4096];
    int got_eacces = 0;
    const char *seg = path;

    for (;;) {
        const char *end = seg;
        while (*end != '\0' && *end != ':')
            end++;
        size_t dir_len = (size_t)(end - seg);

        size_t total_len;
        if (dir_len == 0) {
            total_len = 2 + cmd_len;
            if (total_len < sizeof(candidate)) {
                candidate[0] = '.';
                candidate[1] = '/';
                memcpy(candidate + 2, cmd, cmd_len + 1);
            }
        } else {
            bool has_slash = (seg[dir_len - 1] == '/');
            total_len = dir_len + (has_slash ? 0 : 1) + cmd_len;
            if (total_len < sizeof(candidate)) {
                memcpy(candidate, seg, dir_len);
                size_t pos = dir_len;
                if (!has_slash)
                    candidate[pos++] = '/';
                memcpy(candidate + pos, cmd, cmd_len + 1);
            }
        }

        if (total_len < sizeof(candidate)) {
            execve(candidate, argv, actual_envp);
            if (errno == EACCES) {
                got_eacces = 1;
            } else if (errno != ENOENT && errno != ENOTDIR &&
                       errno != ELOOP && errno != ENAMETOOLONG) {
                return -1;
            }
        }

        if (*end == '\0')
            break;
        seg = end + 1;
    }

    errno = got_eacces ? EACCES : ENOENT;
    return -1;
}

static void nos_write_all_stderr(const char *s, size_t len) {
    while (len > 0) {
        ssize_t n = write(STDERR_FILENO, s, len);
        if (n <= 0) {
            if (n < 0 && errno == EINTR)
                continue;
            break;
        }
        s += n;
        len -= (size_t)n;
    }
}

void nos_write_exec_error(const char *cmd, int errnum) {
    const char *prefix = "starting ";
    const char *mid = " failed (errno=";
    const char *suffix = ")\n";
    nos_write_all_stderr(prefix, 9);
    if (cmd != NULL) {
        size_t n = 0;
        while (cmd[n] != '\0')
            n++;
        nos_write_all_stderr(cmd, n);
    }
    nos_write_all_stderr(mid, 15);
    char numbuf[24];
    size_t pos = sizeof(numbuf);
    unsigned int u = (errnum < 0) ? (unsigned int)(-(long)errnum) : (unsigned int)errnum;
    do {
        numbuf[--pos] = (char)('0' + (u % 10));
        u /= 10;
    } while (u > 0);
    if (errnum < 0)
        numbuf[--pos] = '-';
    nos_write_all_stderr(numbuf + pos, sizeof(numbuf) - pos);
    nos_write_all_stderr(suffix, 2);
}

static volatile sig_atomic_t g_fg_pgid = 0;
static volatile sig_atomic_t g_fg_sig = 0;

static void nos_fg_sig_handler(int sig) {
    int saved = errno;
    pid_t pg = (pid_t)__atomic_load_n(&g_fg_pgid, __ATOMIC_ACQUIRE);
    __atomic_store_n(&g_fg_sig, sig, __ATOMIC_RELEASE);
    if (pg > 0) {
        (void)kill(-pg, sig);
    }
    errno = saved;
}

int nos_execute_fg(const char *cmd, char *const envp[]) {
    if (cmd == NULL) {
        errno = EINVAL;
        return -1;
    }

    sigset_t block_mask, old_mask;
    sigemptyset(&block_mask);
    sigaddset(&block_mask, SIGINT);
    sigaddset(&block_mask, SIGTERM);
    sigaddset(&block_mask, SIGHUP);
    (void)sigprocmask(SIG_BLOCK, &block_mask, &old_mask);

    struct sigaction sa_new, old_int, old_term, old_hup;
    memset(&sa_new, 0, sizeof(sa_new));
    memset(&old_int, 0, sizeof(old_int));
    memset(&old_term, 0, sizeof(old_term));
    memset(&old_hup, 0, sizeof(old_hup));
    sa_new.sa_handler = nos_fg_sig_handler;
    sigemptyset(&sa_new.sa_mask);
    sa_new.sa_flags = 0;

    bool int_saved = (sigaction(SIGINT, &sa_new, &old_int) == 0);
    bool term_saved = (sigaction(SIGTERM, &sa_new, &old_term) == 0);
    bool hup_saved = (sigaction(SIGHUP, &sa_new, &old_hup) == 0);

    pid_t pid = fork();
    if (pid < 0) {
        int err = errno;
        if (int_saved) sigaction(SIGINT, &old_int, NULL);
        if (term_saved) sigaction(SIGTERM, &old_term, NULL);
        if (hup_saved) sigaction(SIGHUP, &old_hup, NULL);
        (void)sigprocmask(SIG_SETMASK, &old_mask, NULL);
        errno = err;
        return -1;
    }

    if (pid == 0) {
        (void)setpgid(0, 0);
        if (int_saved && old_int.sa_handler == SIG_IGN) {
            signal(SIGINT, SIG_IGN);
        } else {
            signal(SIGINT, SIG_DFL);
        }
        if (term_saved && old_term.sa_handler == SIG_IGN) {
            signal(SIGTERM, SIG_IGN);
        } else {
            signal(SIGTERM, SIG_DFL);
        }
        if (hup_saved && old_hup.sa_handler == SIG_IGN) {
            signal(SIGHUP, SIG_IGN);
        } else {
            signal(SIGHUP, SIG_DFL);
        }
        (void)sigprocmask(SIG_SETMASK, &old_mask, NULL);
        nos_close_from(3);
        char *argv[4] = { (char *)"sh", (char *)"-c", (char *)cmd, NULL };
        nos_execve_path("sh", argv, envp);
        _exit(127);
    }

    // Parent: ensure child is in process group `pid` before unblocking signals.
    (void)setpgid(pid, pid);
    __atomic_store_n(&g_fg_sig, 0, __ATOMIC_RELEASE);
    __atomic_store_n(&g_fg_pgid, (sig_atomic_t)pid, __ATOMIC_RELEASE);
    (void)sigprocmask(SIG_SETMASK, &old_mask, NULL);

    int status = 0;
    pid_t ret;
    for (;;) {
        ret = waitpid(pid, &status, 0);
        if (ret < 0 && errno == EINTR)
            continue;
        break;
    }
    int wait_err = (ret < 0) ? errno : 0;

    int fwd_sig = (int)__atomic_load_n(&g_fg_sig, __ATOMIC_ACQUIRE);
    if (fwd_sig != 0 || (ret > 0 && WIFSIGNALED(status))) {
        int kill_sig = (fwd_sig != 0) ? fwd_sig : WTERMSIG(status);
        // Re-signal the process group in case a grandchild spawned right after the first signal,
        // then wait until every member of the group has exited (escalating to SIGKILL after 2s).
        if (kill(-pid, 0) == 0) {
            (void)kill(-pid, kill_sig);
            for (int i = 0; i < 100; i++) {
                while (waitpid(-pid, NULL, WNOHANG) > 0) {}
                if (kill(-pid, 0) != 0 && errno == ESRCH)
                    break;
                struct timespec ts = { 0, 20000000L };
                (void)nanosleep(&ts, NULL);
            }
            if (kill(-pid, 0) == 0) {
                (void)kill(-pid, SIGKILL);
                for (int i = 0; i < 50; i++) {
                    while (waitpid(-pid, NULL, WNOHANG) > 0) {}
                    if (kill(-pid, 0) != 0 && errno == ESRCH)
                        break;
                    struct timespec ts = { 0, 10000000L };
                    (void)nanosleep(&ts, NULL);
                }
            }
        }
    }

    (void)sigprocmask(SIG_BLOCK, &block_mask, NULL);
    __atomic_store_n(&g_fg_pgid, 0, __ATOMIC_RELEASE);
    if (int_saved) sigaction(SIGINT, &old_int, NULL);
    if (term_saved) sigaction(SIGTERM, &old_term, NULL);
    if (hup_saved) sigaction(SIGHUP, &old_hup, NULL);
    (void)sigprocmask(SIG_SETMASK, &old_mask, NULL);

    if (ret < 0) {
        errno = wait_err;
        return -1;
    }
    if (fwd_sig != 0) {
        return 128 + fwd_sig;
    }
    if (WIFEXITED(status))
        return WEXITSTATUS(status);
    if (WIFSIGNALED(status))
        return 128 + WTERMSIG(status);
    return -1;
}
