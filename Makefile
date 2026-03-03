DIRS := kernel arch/x86 drivers fs shell
BUILD_DIR := build
BUILD_DIRS := $(BUILD_DIR) $(BUILD_DIR)/mount $(addprefix $(BUILD_DIR)/, $(DIRS))

SRCS := $(shell find $(DIRS) -type f -name "*.c")
HDRS := $(shell find $(DIRS) -type f -name "*.h")

BOOTASM := $(shell find $(DIRS) -type f -name "boot.asm")
ASM_SRCS := $(shell find $(DIRS) -type f -name "*.asm" -not -name "boot.asm")

LDSCRIPT := link.ld

FILESYSTEM_ROOT := $(shell find . -type d -name "root")

OBJS := $(patsubst %.c,%.o,$(SRCS))
OBJS_BUILT := $(patsubst %.c,$(BUILD_DIR)/%.o,$(SRCS))
ASM_OBJS := $(patsubst %.asm,%.o,$(ASM_SRCS))
ASM_OBJS_BUILT := $(patsubst %.asm,$(BUILD_DIR)/%.o,$(ASM_SRCS))

CC := x86_64-elf-gcc
LD := x86_64-elf-ld
ASM := nasm

WARNINGS := -Wall -Wextra -Wshadow -Wcast-align -Wwrite-strings \
			-Wmissing-prototypes -Wmissing-declarations -Wredundant-decls \
			-Wnested-externs -Winline -Wno-long-long -Wstrict-prototypes \
			-Wno-unused-parameter -Wno-pointer-arith 
CFLAGS := -Werror -O3 -ggdb3 -ffreestanding -fno-common -mcmodel=large -nostdlib \
		  -masm=intel -mno-red-zone -march=native $(WARNINGS)

LDFLAGS := -T $(LDSCRIPT) -nostdlib

ASMFLAGS := -f elf64

QEMU := qemu-system-x86_64
QEMUFLAGS := -machine q35 -bios ../seabios/out/bios.bin -boot strict=on \
			 -debugcon stdio \
			 -enable-kvm -cpu host \
			 -m 16g \
			 -drive format=raw,file=engineos.bin,id=nvm,if=none -device nvme,serial=0,drive=nvm,bootindex=0 \
			 -display sdl -device VGA,vgamem_mb=1024 \
			 -device qemu-xhci -device usb-mouse \
			 -full-screen \
			 -s > qemu.out

all: engineos.bin

run: engineos.bin
	@$(QEMU) $(QEMUFLAGS)

engineos.bin: mkdirs $(BUILD_DIR)/kernel.elf $(BUILD_DIR)/boot.bin filesystem
	@objcopy -O binary build/kernel.elf build/kernel.bin
	@cat build/boot.bin build/kernel.bin > build/bootpartition.bin
	@truncate build/bootpartition.bin -s %1048576
	@cat build/bootpartition.bin build/root.img > $@

$(BUILD_DIR)/kernel.elf: $(ASM_OBJS_BUILT) $(OBJS_BUILT)
	@$(LD) $(LDFLAGS) $(ASM_OBJS_BUILT) $(OBJS_BUILT) -o $@

$(BUILD_DIR)/%.o: %.c
	@$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/%.o: %.asm
	@$(ASM) $(ASMFLAGS) $< -o $@

$(BUILD_DIR)/boot.bin: $(BOOTASM)
	@nasm -f bin $< -o $@

$(BUILD_DIR)/root.img:
	@dd if=/dev/zero of=$@ bs=512 count=8192
	@mkfs.exfat $@

filesystem: $(BUILD_DIR)/root.img
	@sudo mount --onlyonce $< > /dev/null
	@cp -R $(FILESYSTEM_ROOT)/* $(BUILD_DIR)/mount/
	@umount $<

mkdirs:
	@mkdir -p $(BUILD_DIRS)
