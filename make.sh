nasm -f bin -o boot.bin boot.asm
nasm -f elf64 -o kernel_entry.o kernel_entry.asm
nasm -f elf64 -o idt.o idt.asm
nasm -f elf64 -o font.o font.asm
x86_64-elf-gcc -Wall -Wextra -Wpedantic -Werror -ffreestanding -fno-common -mcmodel=large -nostdlib -masm=intel -mno-red-zone -ggdb3 -march=native -O3 -c  \
    kernel.c kernel.h \
    memory.c memory.h \
    print.c print.h \
    bga.c bga.h \
    io.c io.h \
    interrupts.c interrupts.h \
    time.c time.h \
    keyboard.c keyboard.h \
    shell.c shell.h \
    shutils.c shutils.h
x86_64-elf-ld -o kernel.elf -T link.ld -nostdlib \
    kernel_entry.o \
    idt.o \
    kernel.o \
    memory.o \
    print.o \
    bga.o \
    io.o \
    interrupts.o \
    time.o \
    keyboard.o \
    shell.o \
    shutils.o \
    font.o
objcopy -O binary kernel.elf kernel.bin
cat boot.bin kernel.bin > engineos.bin
#objcopy -O binary kernel.elf kernel.bin

qemu-system-x86_64 \
    -enable-kvm \
    -cpu host \
    -drive format=raw,file=engineos.bin \
    -display sdl \
    -device VGA,vgamem_mb=1024 \
    -m 3g \
    -full-screen \
    -D qemu.log \
    -d int,in_asm \
    -s #-S #-nographic

#-bios ../seabios/out/bios.bin \
#-chardev stdio,id=seabios \
#-device isa-debugcon,iobase=0x402,chardev=seabios \

#-device nvme,serial=deadbeef,drive=nvm,bootindex=0 \
#-boot strict=on,menu=on \
