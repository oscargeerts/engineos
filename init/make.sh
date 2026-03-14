#!/bin/bash
nasm -f bin -o boot.bin boot.asm
nasm -f elf64 -o kernel_entry.o kernel_entry.asm
x86_64-elf-gcc -ggdb3 -ffreestanding -nostdlib -mno-red-zone -masm=intel -Oz -fPIE -c -o init.o init.c
x86_64-elf-ld -Ttext 0x7e00 -o init.elf kernel_entry.o init.o
objcopy -O binary init.elf init.bin
cat boot.bin init.bin > bootloader.bin
truncate bootloader.bin -s %4096
