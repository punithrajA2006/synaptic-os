SRC_DIR = src
BUILD_DIR = build

ASM = nasm
CC = gcc
LD = ld
EMU = qemu-system-x86_64

ASM_FLAGS = -f bin
CC_FLAGS = -m32 -ffreestanding -fno-pie -c
LD_FLAGS = -m elf_i386 -Ttext 0x1000 --oformat binary
EMU_FLAGS = -enable-kvm -cpu host -m 512M -device isa-debug-exit,iobase=0x604,iosize=0x02 -drive format=raw,file=

all: clean build run

build:
	mkdir -p $(BUILD_DIR)
	# 1. Bootloader
	$(ASM) $(ASM_FLAGS) $(SRC_DIR)/boot.asm -o $(BUILD_DIR)/boot.bin
	
	# 2. C Files
	$(CC) $(CC_FLAGS) $(SRC_DIR)/kernel.c -o $(BUILD_DIR)/kernel.o
	$(CC) $(CC_FLAGS) $(SRC_DIR)/screen.c -o $(BUILD_DIR)/screen.o
	
	# 3. Compile the new Assembly Interrupts file (as elf32 so C can link to it!)
	$(ASM) -f elf32 $(SRC_DIR)/interrupts.asm -o $(BUILD_DIR)/interrupts.o
	
	# 4. Link everything together! (Notice interrupts.o is added here)
	$(LD) $(LD_FLAGS) $(BUILD_DIR)/kernel.o $(BUILD_DIR)/interrupts.o $(BUILD_DIR)/screen.o -o $(BUILD_DIR)/kernel.bin
	
	cat $(BUILD_DIR)/boot.bin $(BUILD_DIR)/kernel.bin > $(BUILD_DIR)/os_image.bin
	truncate -s 8192 $(BUILD_DIR)/os_image.bin

run: build
	$(EMU) $(EMU_FLAGS)$(BUILD_DIR)/os_image.bin

clean:
	rm -rf $(BUILD_DIR)