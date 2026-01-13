#pragma once
#include "kernel.h"

void *get_paddress(void* laddress);
void map_laddress(void* paddress, void* laddress, unsigned int flags);
