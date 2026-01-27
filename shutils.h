#pragma once

#include <stddef.h>
#include <stdint.h>

#include "memory.h"
#include "print.h"
#include "shell.h"

uint8_t sh_echo(int argc, char** argv);

uint64_t atoh(char* str);
int64_t atoi(char* str);

uint8_t sh_x(int argc, char** argv);
uint8_t sh_x_parsed(uint64_t* addr, uint64_t num);

uint8_t sh_sleep(int argc, char** argv);
