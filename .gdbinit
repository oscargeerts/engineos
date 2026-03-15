set architecture i386:x86-64
set disassembly-flavor intel
set confirm off
target remote localhost:1234
file build/kernel.elf
add-symbol-file build/init.elf 0x7e00
