ASM      := nasm
CC       := gcc
LD       := ld
QEMU     := qemu-system-i386

ASMFLAGS := -f elf32
CFLAGS   := -m32 -ffreestanding -fno-stack-protector -fno-builtin -Wall -Wextra -Iinclude -c
LDFLAGS  := -m elf_i386 -T linker.ld

BUILD_DIR := build
KERNEL    := $(BUILD_DIR)/kernel.bin

ASM_SRCS := src/boot/boot.asm src/cpu/interrupts.asm
C_SRCS   := src/kernel/main.c \
            src/kernel/shell.c \
            src/common/string.c \
            src/cpu/gdt.c \
            src/cpu/idt.c \
            src/cpu/pic.c \
            src/drivers/vga.c \
            src/drivers/timer.c \
            src/drivers/keyboard.c

OBJS := $(patsubst src/%.asm,$(BUILD_DIR)/%.o,$(ASM_SRCS)) \
        $(patsubst src/%.c,$(BUILD_DIR)/%.o,$(C_SRCS))

.PHONY: all run clean

all: $(KERNEL)

$(KERNEL): $(OBJS) linker.ld
	@mkdir -p $(dir $@)
	$(LD) $(LDFLAGS) -o $@ $(OBJS)

$(BUILD_DIR)/%.o: src/%.asm
	@mkdir -p $(dir $@)
	$(ASM) $(ASMFLAGS) $< -o $@

$(BUILD_DIR)/%.o: src/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $< -o $@

run: $(KERNEL)
	$(QEMU) -kernel $(KERNEL)

clean:
	rm -rf $(BUILD_DIR)
