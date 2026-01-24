#pragma once
#include <stddef.h>
#include <stdint.h>
#include "kernel.h"

#define PT_SIZE 0x1000
#define PT_ADDR_MASK 0xffffffffff000
#define PT_ENTRIES 0x200
#define PT_ENTRY_SIZE 0x8
#define PAGE_SIZE 0x200000

#define PML4T_ADDR 0x1000
#define BOOT_PDPT_ADDR 0x2000
#define BOOT_PDT_ADDR 0x3000
//#define PT_ADDR 0x4000

void* memset(void* s, uint8_t c, size_t n);
void* memcpy(void* restrict dst, const void* restrict src, size_t n);
void* memmove(void* dst, const void* src, size_t n);
int memcmp(const void* s1, const void* s2, size_t n);

int strlen(const char* str);
char* strcpy(char* restrict dst, const char* restrict src);
char* strmove(char* restrict dst, const char* restrict src);
int strcmp(const char* s1, const char* s2);
int strncmp(const char* s1, const char* s2, size_t n);
char* strcat(char* restrict s1, char* restrict s2);

void* get_paddress(void* laddress);
void map_laddress(void* paddress, void* laddress, unsigned int flags);

void idpage_map_4gb();
