#include "drivers/vga.h"                // Include VGA text console driver functions
#include "drivers/timer.h"              // Include PIT hardware timer driver
#include "drivers/keyboard.h"           // Include PS/2 keyboard driver
#include "cpu/gdt.h"                    // Include Global Descriptor Table setup
#include "cpu/idt.h"                    // Include Interrupt Descriptor Table setup
#include "cpu/pic.h"                    // Include 8259 PIC remapping setup
#include "kernel/shell.h"               // Include interactive CLI shell

/* Main C entry point called by `boot.asm` after setting up the stack */
void kernel_main(void) {
	vga_init();                         // Clear screen and initialize 80x25 VGA display driver

	vga_write_color("================================================================================", VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK); // Top banner border
	vga_write_color("             TestOS Miniature Kernel - Phase 3 (Interactive Shell)              ", VGA_COLOR_YELLOW, VGA_COLOR_BLUE);        // Title bar
	vga_write_color("================================================================================", VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK); // Bottom banner border
	vga_putchar('\n');                  // Blank line after banner

	vga_log_ok("VGA Text Driver mapped at 0x000B8000 (80x25, auto-scroll)"); // Confirm Phase 1 VGA ready

	gdt_init();                         // Install our 5-entry GDT (Kernel & User segments)
	vga_log_ok("GDT (Global Descriptor Table) loaded: Kernel/User segments ready"); // Log GDT ready

	idt_init();                         // Install 256-entry IDT (32 CPU exceptions + 16 IRQs)
	vga_log_ok("IDT (Interrupt Descriptor Table) loaded: 32 ISRs + 16 IRQs"); // Log IDT ready

	pic_remap();                        // Remap hardware IRQs 0..15 to IDT vectors 32..47
	vga_log_ok("8259 PIC remapped: Hardware IRQs shifted to vectors 32-47"); // Log PIC remapped

	timer_init(100);                    // Start PIT timer at 100 Hz (10 ms per tick) on IRQ 0
	vga_log_ok("PIT System Timer (IRQ0) initialized at 100 Hz (10ms ticks)"); // Log Timer ready

	keyboard_init();                    // Start PS/2 keyboard driver with ring buffer on IRQ 1
	vga_log_ok("PS/2 Keyboard Driver (IRQ1) initialized with 256-byte ring buffer"); // Log Keyboard ready

	__asm__ volatile ("sti");           // Enable hardware interrupts (set Interrupt Flag in EFLAGS)
	vga_log_ok("Hardware Interrupts enabled (STI)"); // Log interrupts active
	vga_putchar('\n');                  // Blank line before shell greeting

	shell_init();                       // Print shell info and display first "TestOS> " prompt
	shell_run();                        // Enter infinite event loop handling keyboard commands
}
