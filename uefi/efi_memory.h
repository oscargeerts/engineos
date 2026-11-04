#pragma once

#include <stddef.h>

#include <efi.h>

#include "../kernel/boot_info.h"

void efi_map_high_2gb();

void* memset(void* s, int c, size_t n);
void* memmove(void* dst, const void* src, size_t n);
void* memcpy(void* restrict dst, const void* restrict src, size_t n);

efi_mmap_t efi_handoff();

void efi_update_virtual_address_map(efi_mmap_t* mmap);
