//
// Created by Carter Mbotho on 2024-10-30.
//
#pragma once

#include <stddef.h>
#include <sys/stat.h>
#include <dirent.h>

typedef struct stat Stat;

int fs_stat(const char *path, struct stat *st);
int fs_lstat(const char *path, struct stat *st);
int fs_fstat(int fd, struct stat *st);

typedef struct dirent Dirent;

Dirent *nos_readdir(DIR *dir);
int nos_read_prompt(const char *prompt, char *buf, size_t buf_len, int echo);

// Closes every file descriptor >= `low`. Meant for a child between fork and exec, so it neither
// allocates nor takes locks: `close_range` on Linux, the process's own fd list on macOS, and a
// bounded loop when neither is available.
void nos_close_from(int low);

// A pipe a signal handler writes each caught signal's number to, one byte each, for a coroutine
// to wait on. Installs the handler for the `count` signals in `signals` (their default action,
// such as ending the process, no longer runs); gives the pipe's read end, or -1 with errno set.
int nos_signal_fd(const int *signals, int count);

// Builds a heap-allocated NULL-terminated envp array merging the current process environment
// with `count` key/value overrides. Must be called BEFORE fork(); free in parent with nos_free_envp.
// Returns NULL if allocation fails (with errno = ENOMEM).
char **nos_build_envp(const char *const *keys, const char *const *vals, size_t count);

// Frees an envp array returned by nos_build_envp.
void nos_free_envp(char **envp);

// Async-signal-safe execve with PATH lookup (safe to call in a forked child).
// If `envp` is NULL, uses the inherited process environment.
int nos_execve_path(const char *cmd, char *const argv[], char *const envp[]);

// Async-signal-safe stderr error report for failed exec in a forked child.
void nos_write_exec_error(const char *cmd, int errnum);

// Executes `sh -c <cmd>` in its own process group, forwarding SIGINT/SIGTERM/SIGHUP
// to the entire child process group and waiting until the group exits.
// Returns the exit status (or 128 + signal), or -1 on fork/wait error (with errno set).
int nos_execute_fg(const char *cmd, char *const envp[]);
