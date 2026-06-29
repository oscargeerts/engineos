#pragma once

#include <stdint.h>
#include <stddef.h>

#define F_OK 0

typedef size_t pid_t;

pid_t fork();

int execv(const char* path, char* const argv[]);
int execve(const char* path, char* const argv[], char* const envp[]);
int execvp(const char* file, char* const argv[]);

pid_t getpid();

int close(int fd);

int access(const char* path, int amode);
