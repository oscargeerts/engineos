#pragma once

#define ENABLE_LOGGING 1

#define QEMU 1

#define PMM_TRACE 0
#define VMM_TRACE 0
#define X2APIC_TRACE 0

#if QEMU
#define KVM 1

#define SERIAL_LOGGING 1

#define ENABLE_ALL_CORES 1

#define XHCI_64_BYTE_CTXS 0

#define PS2 1
#else
#define ENABLE_EXITBOOTSERVICES 1

#define MONITOR_MWAIT 1

#define PCI_STRICT_IO_WIDTH 1

#define XHCI_64_BYTE_CTXS 0

#define NVIDIA_TU102 1
#define DISPLAY_EDID 1
#endif
