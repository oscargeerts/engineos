nasm -f bin -o boot.bin boot.asm
nasm -f elf64 -o kernel_entry.o kernel_entry.asm
x86_64-elf-gcc -ffreestanding -masm=intel -ggdb3 -O2 -c kernel.c kernel.h memory.c memory.h print.c print.h vesa.c vesa.h io.c io.h
x86_64-elf-ld -o kernel.bin -Ttext 0x7e00 --oformat binary kernel_entry.o kernel.o memory.o print.o vesa.o io.o #--oformat binary
cat boot.bin kernel.bin > engineos.bin
#truncate -s 16K engineos.bin

qemu-system-x86_64 -cpu host -enable-kvm -vga std -m 16g -drive format=raw,file=engineos.bin -full-screen #-nographic -s -S
