DIRS := kernel arch/x86 drivers fs shell
BUILD_DIR := build
BUILD_DIRS := $(BUILD_DIR) $(addprefix $(BUILD_DIR)/, $(DIRS))

UEFI_DIR := uefi
UEFI_BUILD_DIR := $(addprefix $(BUILD_DIR)/, $(UEFI_DIR))


SRCS := $(shell find $(DIRS) -type f -name "*.c")
HDRS := $(shell find $(DIRS) -type f -name "*.h")
ASM_SRCS := $(shell find $(DIRS) -type f -name "*.asm" -not -name "boot.asm")

UEFI_SRCS := $(shell find $(UEFI_DIR) -type f -name "*.c")
UEFI_HDRS := $(shell find $(UEFI_DIR) -type f -name "*.h")

BOOTASM := $(shell find $(INIT_DIRS) -type f -name "boot.asm")

LDSCRIPT := link.ld

FILESYSTEM_ROOT := $(shell find . -type d -name "root")
FILESYSTEM_CONTENTS := $(shell find $(FILESYSTEM_ROOT) -type f)

OBJS := $(patsubst %.c,%.o,$(SRCS))
OBJS_BUILT := $(patsubst %.c,$(BUILD_DIR)/%.o,$(SRCS))
ASM_OBJS := $(patsubst %.asm,%.o,$(ASM_SRCS))
ASM_OBJS_BUILT := $(patsubst %.asm,$(BUILD_DIR)/%.o,$(ASM_SRCS))

UEFI_OBJS := $(patsubst %.c,%.o,$(UEFI_SRCS))
UEFI_OBJS_BUILT := $(patsubst %.c,$(BUILD_DIR)/%.o,$(UEFI_SRCS))


CC := x86_64-elf-gcc
LD := x86_64-elf-ld
ASM := nasm

UEFI_CC := x86_64-w64-mingw32-gcc


WARNINGS := -Werror -fmax-errors=0 -Wno-fatal-errors \
			-Wall -Wextra -Wpedantic -Wshadow -Wcast-align -Wwrite-strings \
			-Wmissing-prototypes -Wmissing-declarations -Wredundant-decls \
			-Wnested-externs -Winline -Wno-long-long -Wstrict-prototypes \
			-Wno-unused-function -Wno-pointer-arith

CFLAGS := -O2 -march=native -ggdb3 -ffreestanding -mcmodel=kernel \
		  -nostdlib -fno-common -fno-strict-aliasing -fwrapv -masm=intel \
		  -fstrict-volatile-bitfields -mno-red-zone $(WARNINGS)

LDFLAGS := -T $(LDSCRIPT) -nostdlib

ASMFLAGS := -f elf64

UEFI_CFLAGS := -O2 -march=native -ggdb3 -ffreestanding -nostdlib -masm=intel \
			   -I../gnu-efi/inc -I../gnu-efi/inc/x86_64 -I../gnu-efi/inc/protocol \
			   $(WARNINGS) -Wno-redundant-decls
UEFI_LDFLAGS := -nostdlib -Wl,-dll -shared -Wl,--subsystem,10 -e efi_main

QEMU := qemu-system-x86_64
QEMUFLAGS := -machine q35 -bios /usr/share/ovmf/x64/OVMF.4m.fd -boot strict=on \
			 -enable-kvm -cpu host \
			 -debugcon file:qemu.out \
			 -smp sockets=1,cores=8,threads=2 \
			 -m 16g \
			 -drive format=raw,file=build/efi.img,id=nvm,if=none -device nvme,serial=0,drive=nvm,bootindex=0 \
			 -drive format=raw,file=build/root.img,id=usbdrive,if=none \
			 -display sdl -device VGA,vgamem_mb=1024 \
			 -device qemu-xhci -device usb-storage,drive=usbdrive -device usb-mouse \
			 -full-screen \
			 -s

# qemu-system-x86_64 -bios /usr/share/ovmf/x64/OVMF.4m.fd -drive format=raw,file=efi.img
# QEMUFLAGS := -machine q35 -bios ../seabios/out/bios.bin -boot strict=on \

all: engineos.bin $(BUILD_DIR)/efi.img

run: engineos.bin
	@$(QEMU) $(QEMUFLAGS)

engineos.bin: $(BUILD_DIR)/boot.bin $(BUILD_DIR)/kernel.elf $(BUILD_DIR)/root.img | mkdirs
	@cp build/kernel.elf build/kernel_stripped.elf
	@strip build/kernel_stripped.elf
	@objcopy -O binary build/kernel.elf build/kernel.bin
	@cat build/boot.bin build/kernel_stripped.elf > build/bootpartition.bin
	@truncate build/bootpartition.bin -s %1048576
	@cat build/bootpartition.bin build/root.img > $@

$(BUILD_DIR)/kernel.elf: $(LDSCRIPT) $(ASM_OBJS_BUILT) $(OBJS_BUILT) | mkdirs
	@$(LD) $(LDFLAGS) $(ASM_OBJS_BUILT) $(OBJS_BUILT) -o $@

$(BUILD_DIR)/%.o: %.c $(HDRS) | mkdirs
	@$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/%.o: %.asm | mkdirs
	@$(ASM) $(ASMFLAGS) $< -o $@

$(BUILD_DIR)/boot.bin: $(BOOTASM) | mkdirs
	@nasm -f bin $< -o $@


$(BUILD_DIR)/efi.img: $(UEFI_BUILD_DIR)/BOOTX64.EFI | mkdirs
	@truncate -s 64M $@
	@mkfs.vfat -F 32 $@
	@mmd -i $@ ::/EFI
	@mmd -i $@ ::/EFI/BOOT
	@mcopy -i $@ $< ::/EFI/BOOT

$(UEFI_BUILD_DIR)/BOOTX64.EFI: $(UEFI_OBJS_BUILT) | mkdirs
	@$(UEFI_CC) $(UEFI_LDFLAGS) $(UEFI_OBJS_BUILT) -o $@ 

$(UEFI_BUILD_DIR)/%.o: $(UEFI_DIR)/%.c | mkdirs
	@$(UEFI_CC) $(UEFI_CFLAGS) -c $< -o $@


$(BUILD_DIR)/root.img: $(FILESYSTEM_ROOT) $(FILESYSTEM_CONTENTS) | mkdirs
	@truncate -s 64M $@
	@mkfs.ext4 -d $< $@

mkdirs:
	@mkdir -p $(BUILD_DIRS) $(UEFI_BUILD_DIR)
