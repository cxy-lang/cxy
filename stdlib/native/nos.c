//
// Created by Carter Mbotho on 2024-10-30.
//

#include "nos.h"
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <termios.h>
#include <signal.h>
#include <stdbool.h>
#include <errno.h>
#if __APPLE__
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

static volatile sig_atomic_t g_term_needs_restore = 0;
static int g_term_fd = -1;
static struct termios g_orig_termios;

static void nos_term_sig_handler(int sig)
{
    if (g_term_needs_restore && g_term_fd >= 0) {
        tcsetattr(g_term_fd, TCSANOW, &g_orig_termios);
        (void)write(g_term_fd, "\n", 1);
        g_term_needs_restore = 0;
    }
    signal(sig, SIG_DFL);
    raise(sig);
}

int nos_read_prompt(const char *prompt, char *buf, size_t buf_len, int echo)
{
    if (buf == NULL || buf_len == 0)
        return -1;
    buf[0] = '\0';

    if (!isatty(STDIN_FILENO)) {
        // Non-interactive (pipes/CI): read one line from stdin without prompt
        if (fgets(buf, (int)buf_len, stdin) == NULL)
            return -1;
        size_t len = strlen(buf);
        while (len > 0 && (buf[len - 1] == '\n' || buf[len - 1] == '\r')) {
            buf[--len] = '\0';
        }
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
    bool termsaved = false;

    if (!echo) {
        if (tcgetattr(STDIN_FILENO, &old_term) == 0) {
            g_orig_termios = old_term;
            g_term_fd = STDIN_FILENO;
            g_term_needs_restore = 1;
            termsaved = true;

            memset(&sa_new, 0, sizeof(sa_new));
            sa_new.sa_handler = nos_term_sig_handler;
            sigemptyset(&sa_new.sa_mask);

            sigaction(SIGINT, &sa_new, &sa_old_int);
            sigaction(SIGTERM, &sa_new, &sa_old_term);
            sigaction(SIGHUP, &sa_new, &sa_old_hup);
            sigaction(SIGQUIT, &sa_old_quit, NULL);

            new_term = old_term;
            new_term.c_lflag &= ~(ECHO | ECHOE | ECHOK | ECHONL);
            new_term.c_lflag |= ICANON;
            tcsetattr(STDIN_FILENO, TCSANOW, &new_term);
        }
    }

    size_t pos = 0;
    char c = 0;
    int read_res = 0;
    while (pos + 1 < buf_len) {
        ssize_t n = read(STDIN_FILENO, &c, 1);
        if (n <= 0) {
            read_res = (n == 0 && pos > 0) ? 0 : -1;
            break;
        }
        if (c == '\n' || c == '\r') {
            break;
        }
        buf[pos++] = c;
    }
    buf[pos] = '\0';

    if (!echo && termsaved) {
        tcsetattr(STDIN_FILENO, TCSANOW, &old_term);
        g_term_needs_restore = 0;
        sigaction(SIGINT, &sa_old_int, NULL);
        sigaction(SIGTERM, &sa_old_term, NULL);
        sigaction(SIGHUP, &sa_old_hup, NULL);
        sigaction(SIGQUIT, &sa_old_quit, NULL);
        (void)write(out_fd, "\n", 1);
    }

    if (dev_tty >= 0) {
        close(dev_tty);
    }

    return (read_res < 0) ? -1 : (int)pos;
}

// The highest fd the fallback loop closes when the open ones cannot be listed.
#define NOS_CLOSE_FALLBACK_MAX 65536

void nos_close_from(int low) {
#if __linux__ && defined(SYS_close_range)
    if (syscall(SYS_close_range, (unsigned)low, ~0U, 0) == 0)
        return;
#elif __APPLE__
    // Only the open fds, listed into the stack: no allocation after fork.
    struct proc_fdinfo fds[4096];
    int bytes = proc_pidinfo(getpid(), PROC_PIDLISTFDS, 0, fds, (int)sizeof(fds));
    if (bytes > 0 && bytes < (int)sizeof(fds)) {
        int count = bytes / (int)PROC_PIDLISTFD_SIZE;
        for (int i = 0; i < count; i++) {
            if (fds[i].proc_fd >= low)
                close(fds[i].proc_fd);
        }
        return;
    }
#endif
    long max = sysconf(_SC_OPEN_MAX);
    if (max < 0 || max > NOS_CLOSE_FALLBACK_MAX)
        max = NOS_CLOSE_FALLBACK_MAX;
    for (int fd = low; fd < max; fd++)
        close(fd);
}

// The self-pipe `nos_signal_fd` hands out: [read, write], -1 until first used.
static int nos_signal_pipe[2] = {-1, -1};

static void nos_on_signal(int sig) {
    // Only async-signal-safe calls here: one write, errno kept for the interrupted code.
    int saved = errno;
    unsigned char byte = (unsigned char)sig;
    ssize_t written = write(nos_signal_pipe[1], &byte, 1);
    (void)written;
    errno = saved;
}

int nos_signal_fd(const int *signals, int count) {
    if (nos_signal_pipe[0] < 0) {
        int fds[2];
        if (pipe(fds) != 0)
            return -1;
        for (int i = 0; i < 2; i++) {
            fcntl(fds[i], F_SETFL, fcntl(fds[i], F_GETFL) | O_NONBLOCK);
            fcntl(fds[i], F_SETFD, FD_CLOEXEC);
        }
        nos_signal_pipe[0] = fds[0];
        nos_signal_pipe[1] = fds[1];
    }
    struct sigaction action;
    memset(&action, 0, sizeof(action));
    action.sa_handler = nos_on_signal;
    sigemptyset(&action.sa_mask);
    action.sa_flags = SA_RESTART;
    for (int i = 0; i < count; i++) {
        if (sigaction(signals[i], &action, NULL) != 0)
            return -1;
    }
    return nos_signal_pipe[0];
}
