//
// Created by Carter Mbotho on 2024-10-30.
//
#pragma once

#include <sys/stat.h>
#include <dirent.h>

typedef struct stat Stat;

int fs_stat(const char *path, struct stat *st);
int fs_lstat(const char *path, struct stat *st);
int fs_fstat(int fd, struct stat *st);

#if __APPLE__
typedef struct _Dirent __DARWIN_STRUCT_DIRENTRY __attribute__((__packed__)) Dirent;
#else
typedef struct dirent Dirent;
#endif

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
