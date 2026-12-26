OUTPUT_FORMAT(elf32-i386)         /* Produce a 32-bit x86 ELF executable binary */
ENTRY(start)                        /* Set CPU starting point to `start` symbol in boot.asm */

SECTIONS                            /* Define how sections from .o files are laid out in RAM */
{
	. = 0x100000;                   /* Start loading kernel at 1 MB (avoids BIOS & VGA RAM below 1 MB) */

	.text ALIGN(4K) : {             /* Executable code section, aligned to a 4 KB memory page */
		*(.multiboot)               /* Place Multiboot header FIRST so GRUB/QEMU finds it in first 8 KB */
		*(.text*)                   /* Include all compiled machine code (.text) from all .o files */
	}

	.rodata ALIGN(4K) : {           /* Read-only data section (string literals, lookup tables), 4 KB aligned */
		*(.rodata*)                 /* Include all .rodata sections from all .o files */
	}

	.data ALIGN(4K) : {             /* Initialized global/static variables section, 4 KB aligned */
		*(.data*)                   /* Include all .data sections from all .o files */
	}

	.bss ALIGN(4K) : {              /* Uninitialized global/static variables & stack section, 4 KB aligned */
		*(COMMON)                   /* Include common uninitialized global symbols */
		*(.bss*)                    /* Include .bss sections (e.g. our 16 KB stack, GDT, IDT arrays) */
	}
}
