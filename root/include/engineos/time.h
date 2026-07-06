#pragma once

#include <stddef.h>

#define sleep(seconds) nsleep((seconds)*1000000000);
#define msleep(ms) nsleep((ms)*1000000);
#define usleep(us) nsleep((us)*1000);

size_t gettime();
size_t nsleep(size_t ns);
