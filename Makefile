.EXTRA_PREREQS += $(MAKEFILE_LIST)

SYSROOT := $(shell find . -type d -name "root")
SYSROOT_CONTENTS := $(shell find $(SYSROOT) -type f)

BUILD_DIR := build

KERNEL_SUBDIRS := kernel arch/x86 drivers drivers/usb fs shell
KERNEL_BUILD_SUBDIRS := $(BUILD_DIR) $(addprefix $(BUILD_DIR)/, $(KERNEL_SUBDIRS))

UEFI_DIR := uefi
UEFI_BUILD_DIR := $(addprefix $(BUILD_DIR)/, $(UEFI_DIR))

LIBC_DIR := libc
LIBC_SUBDIRS := stdio stdlib string strings errno ctype sys engineos/ engineos/time engineos/display
LIBC_BUILD_DIR := $(addprefix $(BUILD_DIR)/, $(LIBC_DIR))
LIBC_BUILD_SUBDIRS := $(addprefix $(BUILD_DIR)/$(LIBC_DIR)/, $(LIBC_SUBDIRS))
LIBC_INSTALL_DIR := root/libc

PROGRAM_DIR := root/source
PROGRAM_BUILD_DIR := root/bin


KERNEL_SRCS := $(shell find $(KERNEL_SUBDIRS) -maxdepth 1 -type f -name "*.c")
KERNEL_HDRS := $(shell find $(KERNEL_SUBDIRS) -maxdepth 1 -type f -name "*.h")
KERNEL_ASM_SRCS := $(shell find $(KERNEL_SUBDIRS) -maxdepth 1 -type f -name "*.asm")
KERNEL_LDSCRIPT := link.ld

UEFI_SRCS := $(shell find $(UEFI_DIR) -maxdepth 1 -type f -name "*.c")
UEFI_HDRS := $(shell find $(UEFI_DIR) -maxdepth 1 -type f -name "*.h")

LIBC_SRCS := $(shell find $(LIBC_DIR) -type f -name "*.c")
LIBC_ASM_SRCS := $(shell find $(LIBC_DIR) -type f -name "*.asm")

PROGRAM_SRCS := $(shell find $(PROGRAM_DIR) -type f -name "*.c")


KERNEL_OBJS_BUILT := $(patsubst %.c,$(BUILD_DIR)/%.o,$(KERNEL_SRCS))
KERNEL_ASM_OBJS_BUILT := $(patsubst %.asm,$(BUILD_DIR)/%.o,$(KERNEL_ASM_SRCS))

UEFI_OBJS_BUILT := $(patsubst %.c,$(BUILD_DIR)/%.o,$(UEFI_SRCS))

LIBC_OBJS_BUILT := $(patsubst %.c,$(BUILD_DIR)/%.o,$(LIBC_SRCS))
LIBC_ASM_OBJS_BUILT := $(patsubst %.asm,$(BUILD_DIR)/%.o,$(LIBC_ASM_SRCS))

PROGRAMS_BUILT := $(patsubst $(PROGRAM_DIR)/%.c,$(PROGRAM_BUILD_DIR)/%,$(PROGRAM_SRCS))


CC := x86_64-engineos-gcc
LD := x86_64-engineos-ld
ASM := nasm
AR := x86_64-engineos-ar

UEFI_CC := x86_64-w64-mingw32-gcc
UEFI_LD := x86_64-w64-mingw32-ld


WARNINGS := -Werror -fmax-errors=0 -Wno-fatal-errors \
			-Wall -Wextra -Wshadow -Wcast-align -Wwrite-strings \
			-Wmissing-prototypes -Wmissing-declarations -Wredundant-decls \
			-Wnested-externs -Winline -Wstack-usage=256 \
			-Wno-long-long -Wstrict-prototypes -Wno-unused-function \
			-Wno-pointer-arith -Wno-implicit-fallthrough -Wno-multichar \
			-Wno-empty-body -Wno-dangling-else -Wno-inline -Wno-trigraphs

KERNEL_CFLAGS := -O3 -march=native -ggdb3 -ffreestanding -mcmodel=kernel \
		  -nostdlib -fno-common -masm=intel -mno-red-zone -mno-avx -mno-sse \
		  -fno-omit-frame-pointer -fwrapv -fno-strict-aliasing \
		  -fstrict-volatile-bitfields --sysroot $(SYSROOT) \
		  -I/usr/include/efi $(WARNINGS)

KERNEL_LDFLAGS := -T $(KERNEL_LDSCRIPT) -nostdlib

KERNEL_ASMFLAGS := -f elf64 -g -F dwarf

UEFI_CFLAGS := -O3 -march=native -ffreestanding -mno-stack-arg-probe -nostdlib \
			   -fno-common -fshort-wchar -mno-red-zone -masm=intel \
			   -I/usr/include/efi $(WARNINGS)
UEFI_LDFLAGS := -nostdlib -dll -shared --subsystem 10 -e efi_main

LIBC_CFLAGS := -O2 -march=native -ggdb3 -masm=intel -mno-red-zone $(WARNINGS)

# Attempts to emulate as close as possible to host; can replace with constants if needed
NUM_CORES := $(shell expr $(shell nproc) / 2)
TOTAL_MEM := $(shell free -g | awk 'NR==2 {print $$2}')
XRES := $(shell wayland-info | grep "width: \(.*\) px, height: \(.*\)" | awk '{print $$2}')
YRES := $(shell wayland-info | grep "width: \(.*\) px, height: \(.*\)" | awk '{print $$5}')

QEMU := qemu-system-x86_64
QEMUFLAGS := -machine type=q35,accel=kvm,kernel_irqchip=split \
			 -bios /usr/share/ovmf/x64/OVMF.4m.fd -boot strict=on \
			 -cpu host,hv_time,hv_frequencies,hv_vpindex,hv_ipi,vmware-cpuid-freq=on,migratable=no \
			 -serial file:ovmf.out \
			 -debugcon file:qemu.out \
			 -smp sockets=1,cores=$(NUM_CORES),threads=2 \
			 -m $(TOTAL_MEM)g \
			 -device intel-iommu,intremap=on \
			 -drive format=raw,file=engineos.bin,id=nvm,if=none,aio=io_uring -device nvme,serial=0,drive=nvm,bootindex=0 \
			 -drive format=raw,file=build/root.img,id=usbdrive,if=none \
			 -display sdl -device VGA,vgamem_mb=1024,edid=on,xres=$(XRES),yres=$(YRES) \
			 -device qemu-xhci \
			 -device usb-storage,drive=usbdrive \
			 -device usb-kbd \
			 -device usb-mouse \
			 -audiodev pa,id=snd0 -device ich9-intel-hda -device hda-duplex,audiodev=snd0 \
			 -full-screen \
			 -s


all: engineos.bin

run: engineos.bin
	@$(QEMU) $(QEMUFLAGS)

# Final disk image
EXT4_PT_UUID := 0fc63daf-8483-4772-8e79-3d69d8477de4
engineos.bin: $(BUILD_DIR)/efi.img $(BUILD_DIR)/kernel.elf $(LIBC_INSTALL_DIR)/libc.a $(PROGRAMS_BUILT) $(BUILD_DIR)/root.img | mkdirs
	@truncate -s 130M $@
	@parted -s $@ \
		mklabel gpt \
		mkpart ESP 1MiB 65MiB \
		set 1 esp on \
		mkpart root ext4 65MiB 129MiB \
		type 2 $(EXT4_PT_UUID)
	@mcopy -o -i $(BUILD_DIR)/efi.img $(BUILD_DIR)/kernel.elf ::/engineos
	@dd status=none if=$(BUILD_DIR)/efi.img of=$@ bs=1M seek=1 conv=notrunc
	@dd status=none if=$(BUILD_DIR)/root.img of=$@ bs=65M seek=1 conv=notrunc

# Kernel binary
$(BUILD_DIR)/kernel.elf: $(LDSCRIPT) $(KERNEL_ASM_OBJS_BUILT) $(KERNEL_OBJS_BUILT) | mkdirs
	@$(LD) $(KERNEL_LDFLAGS) $(KERNEL_ASM_OBJS_BUILT) $(KERNEL_OBJS_BUILT) -o $@
	@objcopy --only-keep-debug $(BUILD_DIR)/kernel.elf $(BUILD_DIR)/kernel.sym

$(BUILD_DIR)/%.o: %.c $(KERNEL_HDRS) $(UEFI_HDRS) | mkdirs
	@$(CC) $(KERNEL_CFLAGS) -c $< -o $@

$(BUILD_DIR)/%.o: %.asm | mkdirs
	@$(ASM) $(KERNEL_ASMFLAGS) $< -o $@

# Bootloader EFI application
$(BUILD_DIR)/efi.img: $(UEFI_BUILD_DIR)/bootx64.efi | mkdirs
	@truncate -s 64M $@
	@mkfs.vfat -F 32 $@ > /dev/null
	@mmd -i $@ ::/efi
	@mmd -i $@ ::/efi/boot
	@mcopy -i $@ $< ::/efi/boot
	@mmd -i $@ ::/engineos
	@mmd -i $(BUILD_DIR)/efi.img ::/engineos/font
	@mcopy -o -i $@ $(SYSROOT)/font/inconsolata.bin ::/engineos/font

$(UEFI_BUILD_DIR)/bootx64.efi: $(UEFI_OBJS_BUILT) | mkdirs
	@$(UEFI_LD) $(UEFI_LDFLAGS) $(UEFI_OBJS_BUILT) -o $@

$(UEFI_BUILD_DIR)/%.o: $(UEFI_DIR)/%.c $(UEFI_HDRS) $(KERNEL_HDRS) | mkdirs
	@$(UEFI_CC) $(UEFI_CFLAGS) -c $< -o $@

# C library
$(LIBC_INSTALL_DIR)/libc.a: $(LIBC_OBJS_BUILT) $(LIBC_ASM_OBJS_BUILT) | mkdirs
	@cp $(LIBC_BUILD_DIR)/crt* $(LIBC_INSTALL_DIR)
	@$(AR) rcs $@ $(LIBC_OBJS_BUILT) $(LIBC_ASM_OBJS_BUILT)

$(LIBC_BUILD_DIR)/%.o: $(LIBC_DIR)/%.c | mkdirs
	@$(CC) $(LIBC_CFLAGS) -c $< -o $@

$(LIBC_BUILD_DIR)/%.o: $(LIBC_DIR)/%.asm | mkdirs
	@$(ASM) -f elf64 $< -o $@

# Programs
$(PROGRAM_BUILD_DIR)/%: $(PROGRAM_DIR)/%.c libc | mkdirs
	@$(CC) -O3 -march=native -masm=intel -fno-strict-aliasing $< -o $@

# Root filesystem
$(BUILD_DIR)/root.img: $(SYSROOT) $(SYSROOT_CONTENTS) libc | mkdirs
	@truncate -s 64M $@
	@mkfs.ext4 -F -F -d $< $@ > /dev/null 2>&1

# Other
mkdirs:
	@mkdir -p $(KERNEL_BUILD_SUBDIRS) $(UEFI_BUILD_DIR) $(LIBC_BUILD_DIR) $(LIBC_BUILD_SUBDIRS) $(PROGRAM_BUILD_DIR)
