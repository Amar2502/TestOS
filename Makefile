# Assembler tool (Netwide Assembler) for .asm files
ASM      := nasm
# C Compiler tool (GNU C Compiler) for .c files
CC       := gcc
# Linker tool (GNU Linker) to combine .o files into kernel.bin
LD       := ld
# x86 virtual machine emulator to boot and run the OS
QEMU     := qemu-system-i386

# Assemble into 32-bit ELF object format
ASMFLAGS := -f elf32
# Compile as 32-bit, bare-metal (no OS/libc), no stack canary, no built-in stdlib assumptions, all warnings on, look in include/
CFLAGS   := -m32 -ffreestanding -fno-stack-protector -fno-builtin -Wall -Wextra -Iinclude -c
# Link as 32-bit x86 ELF using our custom memory layout script linker.ld
LDFLAGS  := -m elf_i386 -T linker.ld

# Output folder for all compiled .o files and final kernel binary
BUILD_DIR := build
# Path to the final bootable kernel binary
KERNEL    := $(BUILD_DIR)/kernel.bin

# List of all Assembly source files
ASM_SRCS := src/boot/boot.asm src/cpu/interrupts.asm
# List of all C source files across kernel, common, cpu, and drivers
C_SRCS   := src/kernel/main.c \
            src/kernel/shell.c \
            src/common/string.c \
            src/cpu/gdt.c \
            src/cpu/idt.c \
            src/cpu/pic.c \
            src/drivers/vga.c \
            src/drivers/timer.c \
            src/drivers/keyboard.c

# Convert every src/*.asm and src/*.c path into a matching build/*.o path
OBJS := $(patsubst src/%.asm,$(BUILD_DIR)/%.o,$(ASM_SRCS)) \
        $(patsubst src/%.c,$(BUILD_DIR)/%.o,$(C_SRCS))

# Mark these targets as actions, not real filenames
.PHONY: all run clean

# Default target (`make`): builds build/kernel.bin
all: $(KERNEL)

# Link all .o object files into the final bootable kernel binary
$(KERNEL): $(OBJS) linker.ld
	@mkdir -p $(dir $@)
	$(LD) $(LDFLAGS) -o $@ $(OBJS)

# Pattern rule: assemble any src/*.asm file into build/*.o
$(BUILD_DIR)/%.o: src/%.asm
	@mkdir -p $(dir $@)
	$(ASM) $(ASMFLAGS) $< -o $@

# Pattern rule: compile any src/*.c file into build/*.o
$(BUILD_DIR)/%.o: src/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $< -o $@

# Build the kernel and launch it inside QEMU (`make run`)
run: $(KERNEL)
	$(QEMU) -kernel $(KERNEL)

# Delete all generated build artifacts (`make clean`)
clean:
	rm -rf $(BUILD_DIR)
