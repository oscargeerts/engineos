nasm -f bin -o boot.bin boot.asm
nasm -f elf64 -o kernel_entry.o kernel_entry.asm
nasm -f elf64 -o idt.o idt.asm
x86_64-elf-gcc -Wall -Wextra -Wpedantic -Werror -ffreestanding -fno-common -mcmodel=large -nostdlib -masm=intel -mno-red-zone -ggdb3 -march=native -O3 -c  \
    kernel.c kernel.h \
    memory.c memory.h \
    io.c io.h \
    pci.c pci.h \
    usb.c usb.h \
    bga.c bga.h \
    exfat.c exfat.h \
    print.c print.h \
    interrupts.c interrupts.h \
    nvme.c nvme.h \
    time.c time.h \
    keyboard.c keyboard.h \
    shell.c shell.h \
    shutils.c shutils.h
x86_64-elf-ld -o kernel.elf -T link.ld -nostdlib \
    kernel_entry.o \
    idt.o \
    kernel.o \
    memory.o \
    io.o \
    pci.o \
    usb.o \
    bga.o \
    exfat.o \
    print.o \
    interrupts.o \
    nvme.o \
    time.o \
    keyboard.o \
    shell.o \
    shutils.o
objcopy -O binary kernel.elf kernel.bin
cat boot.bin kernel.bin > bootpartition.bin
truncate bootpartition.bin -s %1048576
cat bootpartition.bin ef.img > engineos.bin

qemu-system-x86_64 \
    -machine q35 \
    -bios ../seabios/out/bios.bin \
    -boot strict=on \
    -debugcon stdio \
    -enable-kvm \
    -cpu host \
    -m 16g \
    -drive format=raw,file=engineos.bin,id=nvm,if=none \
    -device nvme,serial=0,drive=nvm,bootindex=0 \
    -display sdl \
    -device VGA,vgamem_mb=1024 \
    -device qemu-xhci \
    -device usb-mouse \
    -full-screen \
    -D qemu.log \
    -d int,in_asm \
    -s > qemu.out #-S #-nographic
#    -chardev stdio,id=seabios \
#    -device isa-debugcon,iobase=0x402,chardev=seabios \
