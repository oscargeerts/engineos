#pragma once

#include "sys/types.h"

#define F_RDLCK 1
#define F_WRLCK 2
#define F_SETLKW 3

#define O_RDONLY 0
#define O_WRONLY 1
#define O_RDWR 2
#define O_CREAT 4
#define O_TRUNC 8

struct flock {
    short l_type;
    short l_whence;
    off_t l_start;
    off_t l_len;
    pid_t l_pid;
};

int open(const char* path, int flags, ...);
int fcntl(int fildes, int cmd, ...);
