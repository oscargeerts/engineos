# engineos: an exokernel for modern computers.

engineos is an operating system consisting of an bootloader, exokernel, and libraryOS, written for x86_64 with UEFI.

## Features

- Extremely fast boot due to custom UEFI bootloader (especially in QEMU/KVM).
- USB xHCI keyboard support
- NVMe drive support with GPT parsing.
- Arbitrary resolution and font size support (GOP/EDID detection)
- SMP-compatible; all APs initialised during (and help with!) boot
- Ext4 read support (mostly for kernel use; served to userspace via placeholder non exokernel fopen/fclose)
- Userspace display and keyboard devices served via direct mapping of relevant memery and routing ISRs
- Doom (doomgeneric) port, unfortunately using some placeholder APIs
- Kernel-mode debug shell; will replace once I figure out IPC.

## Current short-term goals

- Getting multitasking to work.  At the moment, proc_exec() jumps directly to usermode, but should pass the process to the scheduler.
- IPC
- Adding more runtime debugging tools such as DWARF struct metadata parsing (for pretty-printing struct fields at runtime automatically)
- Replacing various syscalls to have the kernel perform less management (e.g. don't map virtual memory, instead give physical frames and ability to get kernel to edit page tables; obviously no fopen/fclose etc.)
