/*
 * TestOS Kernel - Main Entry Point (Phase 3: Interactive CLI Shell)
 */

#include "drivers/vga.h"
#include "drivers/timer.h"
#include "drivers/keyboard.h"
#include "cpu/gdt.h"
#include "cpu/idt.h"
#include "cpu/pic.h"
#include "kernel/shell.h"

void kernel_main(void) {
	vga_init();

	vga_write_color("================================================================================", VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
	vga_write_color("             TestOS Miniature Kernel - Phase 3 (Interactive Shell)              ", VGA_COLOR_YELLOW, VGA_COLOR_BLUE);
	vga_write_color("================================================================================", VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
	vga_putchar('\n');

	vga_log_ok("VGA Text Driver mapped at 0x000B8000 (80x25, auto-scroll)");

	gdt_init();
	vga_log_ok("GDT (Global Descriptor Table) loaded: Kernel/User segments ready");

	idt_init();
	vga_log_ok("IDT (Interrupt Descriptor Table) loaded: 32 ISRs + 16 IRQs");

	pic_remap();
	vga_log_ok("8259 PIC remapped: Hardware IRQs shifted to vectors 32-47");

	timer_init(100);
	vga_log_ok("PIT System Timer (IRQ0) initialized at 100 Hz (10ms ticks)");

	keyboard_init();
	vga_log_ok("PS/2 Keyboard Driver (IRQ1) initialized with 256-byte ring buffer");

	__asm__ volatile ("sti");
	vga_log_ok("Hardware Interrupts enabled (STI)");
	vga_putchar('\n');

	shell_init();
	shell_run();
}
