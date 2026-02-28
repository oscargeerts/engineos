#pragma once

#include <stdint.h>

__attribute__((naked)) void outb(uint16_t port, uint8_t data);
__attribute__((naked)) void outw(uint16_t port, uint16_t data);
__attribute__((naked)) void outd(uint16_t port, uint32_t data);

__attribute__((naked)) uint8_t inb(uint16_t port);
__attribute__((naked)) uint16_t inw(uint16_t port);
__attribute__((naked)) uint32_t ind(uint16_t port);
