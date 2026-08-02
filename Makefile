# Compiler and Assembler definitions
CC = gcc
AS = nasm
LINKER = ld

# Flags
CFLAGS = -m32 -nostdlib -fno-builtin -fno-stack-protector -nostartfiles -nodefaultlibs -Wall -Wextra -c
ASFLAGS = -f elf32
LDFLAGS = -m elf_i386 -T linker.ld

# Directories
SRC_DIR = src
BUILD_DIR = build

# Output binary name
KERNEL_BIN = $(BUILD_DIR)/myos.bin

# Object files track (Updated for Week 3 GDT expansion)
OBJS = $(BUILD_DIR)/boot.o \
       $(BUILD_DIR)/gdt_asm.o \
       $(BUILD_DIR)/gdt.o \
	   $(BUILD_DIR)/idt_asm.o \
       $(BUILD_DIR)/idt.o \
	   $(BUILD_DIR)/pic.o \
	   $(BUILD_DIR)/string.o \
	   $(BUILD_DIR)/shell.o \
       $(BUILD_DIR)/kernel.o

all: $(KERNEL_BIN)

# Target recipes (Add these below your other .o files compilation rules)
$(BUILD_DIR)/string.o: $(SRC_DIR)/kernel/string.c
	@mkdir -p $(BUILD_DIR)
	$(CC) $(CFLAGS) $< -o $@

$(BUILD_DIR)/shell.o: $(SRC_DIR)/kernel/shell.c
	@mkdir -p $(BUILD_DIR)
	$(CC) $(CFLAGS) $< -o $@


$(BUILD_DIR)/pic.o: $(SRC_DIR)/kernel/pic.c
	@mkdir -p $(BUILD_DIR)
	$(CC) $(CFLAGS) $< -o $@

$(BUILD_DIR)/idt_asm.o: $(SRC_DIR)/boot/idt.asm
	@mkdir -p $(BUILD_DIR)
	$(AS) $(ASFLAGS) $< -o $@

$(BUILD_DIR)/idt.o: $(SRC_DIR)/kernel/idt.c
	@mkdir -p $(BUILD_DIR)
	$(CC) $(CFLAGS) $< -o $@

# Compile Boot Assembly Entrypoint
$(BUILD_DIR)/boot.o: $(SRC_DIR)/boot/boot.asm
	@mkdir -p $(BUILD_DIR)
	$(AS) $(ASFLAGS) $< -o $@

# Compile GDT Low-Level Assembly Pointer Flush
$(BUILD_DIR)/gdt_asm.o: $(SRC_DIR)/boot/gdt.asm
	@mkdir -p $(BUILD_DIR)
	$(AS) $(ASFLAGS) $< -o $@

# Compile GDT Core Architecture C Setup
$(BUILD_DIR)/gdt.o: $(SRC_DIR)/kernel/gdt.c
	@mkdir -p $(BUILD_DIR)
	$(CC) $(CFLAGS) $< -o $@

# Compile Main Kernel C Code
$(BUILD_DIR)/kernel.o: $(SRC_DIR)/kernel/kernel.c
	@mkdir -p $(BUILD_DIR)
	$(CC) $(CFLAGS) $< -o $@

# Link everything together into the final kernel binary
$(KERNEL_BIN): $(OBJS)
	$(LINKER) $(LDFLAGS) $(OBJS) -o $(KERNEL_BIN)

# Run the kernel inside QEMU emulator
run: all
	qemu-system-i386 -kernel $(KERNEL_BIN)

# Clean build directory
clean:
	rm -rf $(BUILD_DIR)