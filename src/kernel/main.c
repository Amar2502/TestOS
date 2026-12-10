/*
 * TestOS Kernel - Main Entry Point
 */

#include "drivers/vga.h"
#include "drivers/timer.h"
#include "drivers/keyboard.h"
#include "cpu/gdt.h"
#include "cpu/idt.h"
#include "cpu/pic.h"

void kernel_main(void) {
	vga_init();

	vga_write_color("================================================================================", VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
	vga_write_color("                TestOS Miniature Kernel - Phase 2 (Interrupts)                  ", VGA_COLOR_YELLOW, VGA_COLOR_BLUE);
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
	vga_log_ok("PS/2 Keyboard Driver (IRQ1) initialized on port 0x60");

	__asm__ volatile ("sti");
	vga_log_ok("Hardware Interrupts enabled (STI)");
	vga_putchar('\n');

	vga_log_info("Type on your keyboard to test IRQ1! Press F1 to view PIT timer uptime.");
	vga_putchar('\n');
	vga_write("TestOS> ");

	for (;;) {
		__asm__ volatile ("hlt");
	}
}
