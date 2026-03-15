DIRS := kernel arch/x86 drivers fs shell
INIT_DIRS := init
BUILD_DIR := build
BUILD_DIRS := $(BUILD_DIR) $(addprefix $(BUILD_DIR)/, $(INIT_DIRS)) $(addprefix $(BUILD_DIR)/, $(DIRS))

SRCS := $(shell find $(DIRS) -type f -name "*.c")
HDRS := $(shell find $(DIRS) -type f -name "*.h")
ASM_SRCS := $(shell find $(DIRS) -type f -name "*.asm" -not -name "boot.asm")

BOOTASM := $(shell find $(INIT_DIRS) -type f -name "boot.asm")
INIT_SRCS := $(shell find $(INIT_DIRS) -type f -name "*.c")
INIT_HDRS := $(shell find $(INIT_DIRS) -type f -name "*.h")
INIT_ASM_SRCS := $(shell find $(INIT_DIRS) -type f -name "*.asm" -not -name "boot.asm")

LDSCRIPT := link.ld

FILESYSTEM_ROOT := $(shell find . -type d -name "root")

OBJS := $(patsubst %.c,%.o,$(SRCS))
OBJS_BUILT := $(patsubst %.c,$(BUILD_DIR)/%.o,$(SRCS))
ASM_OBJS := $(patsubst %.asm,%.o,$(ASM_SRCS))
ASM_OBJS_BUILT := $(patsubst %.asm,$(BUILD_DIR)/%.o,$(ASM_SRCS))

INIT_OBJS := $(patsubst %.c,%.o,$(INIT_SRCS))
INIT_OBJS_BUILT := $(patsubst %.c,$(BUILD_DIR)/%.o,$(INIT_SRCS))
INIT_ASM_OBJS := $(patsubst %.asm,%.o,$(INIT_ASM_SRCS))
INIT_ASM_OBJS_BUILT := $(patsubst %.asm,$(BUILD_DIR)/%.o,$(INIT_ASM_SRCS))

CC := x86_64-elf-gcc
LD := x86_64-elf-ld
ASM := nasm

WARNINGS := -Wall -Wextra -Wshadow -Wcast-align -Wwrite-strings \
			-Wmissing-prototypes -Wmissing-declarations -Wredundant-decls \
			-Wnested-externs -Winline -Wno-long-long -Wstrict-prototypes \
			-Wno-unused-parameter -Wno-pointer-arith 
CFLAGS := -Werror -O3 -ggdb3 -ffreestanding -fno-common -mcmodel=kernel -nostdlib \
		  -masm=intel -mno-red-zone -march=native $(WARNINGS)

LDFLAGS := -T $(LDSCRIPT) -nostdlib
INIT_LDFLAGS := -Ttext 0x7e00 -nostdlib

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

engineos.bin: mkdirs $(BUILD_DIR)/boot.bin $(BUILD_DIR)/init.elf $(BUILD_DIR)/kernel.elf $(BUILD_DIR)/root.img
	@objcopy -O binary build/init.elf build/init.bin
	@objcopy -O binary build/kernel.elf build/kernel.bin
	@cat build/boot.bin build/init.bin > build/bootloader.bin
	@truncate build/bootloader.bin -s 33792
	@cat build/bootloader.bin build/kernel.elf > build/bootpartition.bin
	@truncate build/bootpartition.bin -s %1048576
	@cat build/bootpartition.bin build/root.img > $@

$(BUILD_DIR)/init.elf: $(INIT_ASM_OBJS_BUILT) $(INIT_OBJS_BUILT)
	@$(LD) $(INIT_LDFLAGS) $(INIT_ASM_OBJS_BUILT) $(INIT_OBJS_BUILT) -o $@

$(BUILD_DIR)/kernel.elf: $(LDSCRIPT) $(ASM_OBJS_BUILT) $(OBJS_BUILT)
	@$(LD) $(LDFLAGS) $(ASM_OBJS_BUILT) $(OBJS_BUILT) -o $@

$(BUILD_DIR)/%.o: %.c $(HDRS)
	@$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/%.o: %.asm
	@$(ASM) $(ASMFLAGS) $< -o $@

$(BUILD_DIR)/boot.bin: $(BOOTASM)
	@nasm -f bin $< -o $@

$(BUILD_DIR)/root.img:
	@dd if=/dev/zero of=$@ bs=512 count=65536
	@mkfs.ext4 -d $(FILESYSTEM_ROOT) $@

mkdirs:
	@mkdir -p $(BUILD_DIRS)
