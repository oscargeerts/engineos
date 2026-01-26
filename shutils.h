#pragma once

#include <stddef.h>
#include <stdint.h>

#include "memory.h"
#include "print.h"
#include "shell.h"

uint8_t sh_exit();
uint8_t sh_echo(int argc, char** argv);
