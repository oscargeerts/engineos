#pragma once

#define ENABLE_LOGGING 1

#define QEMU 1

#define PMM_TRACE 0
#define VMM_TRACE 0
#define X2APIC_TRACE 0

#if QEMU
#define DEFERED_LOGGING 1

#define KVM 1

#define SERIAL_LOGGING 1

#define ENABLE_SMP 1

#define PCI_STRICT_IO_WIDTH 0
#else
#define DEFERED_LOGGING 0

#define ENABLE_EXITBOOTSERVICES 1

#define ENABLE_SMP 0

#define MONITOR_MWAIT 1

#define PCI_STRICT_IO_WIDTH 1

#define NVIDIA_TU102 1

#define DISPLAY_EDID 1
#endif
