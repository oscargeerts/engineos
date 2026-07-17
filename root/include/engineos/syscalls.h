#pragma once

#include <stddef.h>

#define SYS_EXEC 0
#define SYS_EXIT 1
#define SYS_PRINT 2
#define SYS_GETTIME 3
#define SYS_SLEEP_NS 4
#define SYS_CLEAR_LINE 5
#define SYS_REBOOT 6
#define SYS_MAP_DEVICE 7
#define SYS_UNMAP_DEVICE 8
#define SYS_FOPEN 9
#define SYS_FCLOSE 10
#define SYS_ALLOC_PAGES 11
#define SYS_FREE_PAGES 12

#define DEVICE_ID_KEYBOARD 0
#define DEVICE_ID_DISPLAY 1
#define DEVICE_ID_TTY 2

void* sc_map_device(size_t device_id, void* args);
void sc_unmap_device(size_t device_id, void* device);
