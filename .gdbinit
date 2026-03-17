set architecture i386:x86-64
set disassembly-flavor intel
set confirm off
target remote localhost:1234
file build/kernel.elf
