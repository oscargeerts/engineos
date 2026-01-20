nasm -f bin -o boot.bin boot.asm
nasm -f elf64 -o kernel_entry.o kernel_entry.asm
nasm -f elf64 -o idt.o idt.asm
nasm -f elf64 -o font.o font.asm
gcc -ffreestanding -fno-stack-protector -nostdlib -masm=intel -mno-red-zone -ggdb3 -O3 -c \
    kernel.c kernel.h \
    memory.c memory.h \
    print.c print.h \
    bga.c bga.h \
    io.c io.h \
    interupts.c interupts.h \
    keyboard.c keyboard.h
ld -o kernel.bin -z max-page-size=0x1000 -Ttext 0x7e00 --oformat binary \
    kernel_entry.o \
    idt.o \
    kernel.o \
    memory.o \
    print.o \
    bga.o \
    io.o \
    interupts.o \
    keyboard.o \
    font.o
cat boot.bin kernel.bin > engineos.bin
#truncate -s 16K engineos.bin

qemu-system-x86_64 -enable-kvm -cpu host -display sdl -device VGA,vgamem_mb=64  -m 8g -drive format=raw,file=engineos.bin,media=disk -full-screen
#-D qemu.log -d int,in_asm -s -S #-nographic
