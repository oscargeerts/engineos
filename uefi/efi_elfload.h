#pragma once

#include "../kernel/elf.h"

elf_phdr_t* elf_load_kernel_tls(void* kernelbuf);
void* elf_load_kernel(void* kernelbuf, size_t* restrict kernel_loaded_size);
