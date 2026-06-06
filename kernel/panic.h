#pragma once

#include <stddef.h>
#include <stdint.h>

__attribute__((noreturn)) void panic(const char* fmt, ...);
