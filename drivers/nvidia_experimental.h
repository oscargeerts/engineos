#pragma once

#define NVIDIA_ID_TU102 0x1620

#define TU102_BAR0_SIZE 0x1000000
#define TU102_BAR12_SIZE 0x10000000
#define TU102_BAR34_SIZE 0x2000000

int nv_initialise(void* base);
