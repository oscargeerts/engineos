#pragma once

#include <stddef.h>

extern bool panic_active;

__attribute__((noreturn)) void panic(const char* fmt, ...);
