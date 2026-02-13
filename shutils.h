#pragma once

#include <stddef.h>
#include <stdint.h>

#include "memory.h"
#include "print.h"
#include "shell.h"

#define SH_X_NO_PRINT_ADDRESSES 0
#define SH_X_PRINT_ADDRESSES 1

uint8_t sh_cd(int argc, char** argv);

uint8_t sh_echo(int argc, char** argv);

int64_t atoi_hex(char* str);
int64_t atoi_dec(char* str);
int64_t atoi(char* str);

uint8_t sh_x(int argc, char** argv);
uint8_t sh_x_parsed(uint64_t* addr, uint64_t num, uint64_t cols, uint8_t print_addresses);

uint8_t sh_sleep(int argc, char** argv);

uint8_t sh_read(int argc, char** argv);

uint8_t sh_ls(int argc, char** argv);

uint8_t sh_memset(int argc, char** argv);
uint8_t sh_memcpy(int argc, char** argv);

uint8_t sh_cmp(int argc, char** argv);

uint8_t sh_pciprobe(int argc, char** argv);
uint8_t sh_pci_list_devices();
uint8_t sh_pci_list_device_registers(uint8_t bus, uint8_t dev, uint8_t func);
