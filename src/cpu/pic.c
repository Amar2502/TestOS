#include "cpu/pic.h"
#include "common/io.h"

void pic_remap(void) {
	/* ICW1: Start initialization sequence in cascade mode */
	outb(PIC1_COMMAND, 0x11);
	io_wait();
	outb(PIC2_COMMAND, 0x11);
	io_wait();

	/* ICW2: Set vector offsets (Master = 0x20 / 32, Slave = 0x28 / 40) */
	outb(PIC1_DATA, 0x20);
	io_wait();
	outb(PIC2_DATA, 0x28);
	io_wait();

	/* ICW3: Configure cascade wiring on IRQ2 */
	outb(PIC1_DATA, 0x04);
	io_wait();
	outb(PIC2_DATA, 0x02);
	io_wait();

	/* ICW4: 8086/88 mode */
	outb(PIC1_DATA, 0x01);
	io_wait();
	outb(PIC2_DATA, 0x01);
	io_wait();

	/* Mask all hardware IRQs except cascade IRQ2 */
	outb(PIC1_DATA, 0xFB);
	outb(PIC2_DATA, 0xFF);
}

void pic_send_eoi(uint8_t irq) {
	if (irq >= 8) {
		outb(PIC2_COMMAND, PIC_EOI);
	}
	outb(PIC1_COMMAND, PIC_EOI);
}

void pic_set_mask(uint8_t irq_line) {
	uint16_t port;
	uint8_t value;

	if (irq_line < 8) {
		port = PIC1_DATA;
	} else {
		port = PIC2_DATA;
		irq_line -= 8;
	}
	value = (uint8_t)(inb(port) | (1 << irq_line));
	outb(port, value);
}

void pic_clear_mask(uint8_t irq_line) {
	uint16_t port;
	uint8_t value;

	if (irq_line < 8) {
		port = PIC1_DATA;
	} else {
		port = PIC2_DATA;
		irq_line -= 8;
	}
	value = (uint8_t)(inb(port) & ~(1 << irq_line));
	outb(port, value);
}
