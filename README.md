# TestOS

A modular 32-bit x86 miniature operating system kernel written from scratch in Assembly and C.

## Project Structure

```text
TestOS/
├── docs/                  # Architecture & phase documentation
│   ├── Explain.md         # Phase 1: Line-by-line guide to bootloader & VGA kernel
│   ├── PHASE2.md          # Phase 2: GDT, IDT, 8259 PIC, PIT Timer & PS/2 Keyboard
│   └── PHASE3.md          # Phase 3: Freestanding string lib, ring buffer & CLI Shell
├── include/               # Public module header files
│   ├── common/            # Freestanding types, port I/O & string library
│   ├── cpu/               # x86 descriptor tables & PIC (gdt.h, idt.h, pic.h)
│   ├── drivers/           # Hardware device drivers (vga.h, timer.h, keyboard.h)
│   └── kernel/            # Kernel subsystem headers (shell.h)
├── src/                   # Kernel & driver implementations
│   ├── boot/              # Multiboot assembly entry point (boot.asm)
│   ├── common/            # Freestanding string & memory utilities (string.c)
│   ├── cpu/               # GDT, IDT, PIC & ISR/IRQ assembly stubs
│   ├── drivers/           # VGA console, PIT timer & PS/2 keyboard drivers
│   └── kernel/            # Kernel main entry & interactive CLI shell
├── build/                 # Compiled object files and kernel binary (generated)
├── linker.ld              # ELF32 memory layout script (1 MB base address)
├── Makefile               # Modular build system
└── run.sh                 # Convenience build-and-boot script
```

## Prerequisites (Linux / WSL)

```bash
sudo apt update && sudo apt install -y make nasm gcc gcc-multilib binutils qemu-system-x86
```

## Build & Run

```bash
./run.sh
```

Or using `make` directly:

```bash
make        # Build build/kernel.bin
make run    # Build and launch in QEMU
make clean  # Remove build/ artifacts
```
