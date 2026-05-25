#pragma once

#include <stdint.h>
#include <stddef.h>

typedef int pid_t;

pid_t fork();

int execv(const char* path, char* const argv[]);
int execve(const char* path, char* const argv[], char* const envp[]);
int execvp(const char* file, char* const argv[]);

pid_t getpid();
