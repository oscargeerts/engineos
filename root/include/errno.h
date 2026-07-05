#pragma once

#include <stddef.h>

#define EINTR 4
#define EEXIST 17
#define EISDIR 21

size_t* errno_addr();
#define errno (*errno_addr())
