SRC_DIR = src
BUILD_DIR = build

ASM = nasm
CC = gcc
LD = ld
EMU = qemu-system-x86_64

ASM_FLAGS = -f bin
# These flags tell gcc to compile raw 32-bit C code without any Linux standard libraries
CC_FLAGS = -m32 -ffreestanding -fno-pie -c
LD_FLAGS = -m elf_i386 -Ttext 0x1000 --oformat binary
EMU_FLAGS = -enable-kvm -cpu host -m 512M -display sdl -drive format=raw,file=

all: clean build run

build:
	mkdir -p $(BUILD_DIR)
	$(ASM) $(ASM_FLAGS) $(SRC_DIR)/boot.asm -o $(BUILD_DIR)/boot.bin
	$(CC) $(CC_FLAGS) $(SRC_DIR)/kernel.c -o $(BUILD_DIR)/kernel.o
	$(LD) $(LD_FLAGS) $(BUILD_DIR)/kernel.o -o $(BUILD_DIR)/kernel.bin
	
	# Stitch the bootloader and the kernel together
	cat $(BUILD_DIR)/boot.bin $(BUILD_DIR)/kernel.bin > $(BUILD_DIR)/os_image.bin
	
	# Pad the virtual hard drive to exactly 16 sectors so QEMU doesn't complain
	truncate -s 8192 $(BUILD_DIR)/os_image.bin

run: build
	$(EMU) $(EMU_FLAGS)$(BUILD_DIR)/os_image.bin

clean:
	rm -rf $(BUILD_DIR)