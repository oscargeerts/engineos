#pragma once

#include "cpu_info.h"

void __attribute__((naked)) ctx_switch(tcb_t* from, tcb_t* to);
