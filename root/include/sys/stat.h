#pragma once

#define S_IWUSR 0x80
#define S_IRUSR 0x100

typedef unsigned long int mode_t;

int mkdir(const char *path, mode_t mode);
