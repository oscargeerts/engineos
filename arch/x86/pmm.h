#pragma once

#include <stdint.h>
#include <stddef.h>

#include "../../uefi/efi_main.h"

typedef uintptr_t paddr_t;

size_t PMM_get_paddr_space_max();
int PMM_initialise(efi_mmap_t* memory_map);
