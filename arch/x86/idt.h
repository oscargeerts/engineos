#pragma once

#include "interrupts.h"

extern void (*ISR_table[IDT_MAX_INTERUPTS])();
