#include "cpu/pic.h"                    // Include PIC port constants and function prototypes
#include "common/io.h"                  // Include outb(), inb(), and io_wait() helpers

/* Reprogram Master & Slave 8259 PICs so IRQs 0..15 map to IDT vectors 32..47 */
void pic_remap(void) {
	/* ICW1 (Initialization Command Word 1): Begin setup sequence in cascade mode */
	outb(PIC1_COMMAND, 0x11);           // Tell Master PIC to expect 3 more config bytes (ICW2-4)
	io_wait();                          // Wait briefly for Master PIC to process command
	outb(PIC2_COMMAND, 0x11);           // Tell Slave PIC to expect 3 more config bytes (ICW2-4)
	io_wait();                          // Wait briefly for Slave PIC to process command

	/* ICW2: Set starting IDT vector offsets so IRQs don't collide with CPU exceptions */
	outb(PIC1_DATA, 0x20);              // Remap Master PIC (IRQ 0..7) to start at vector 32 (0x20)
	io_wait();                          // Short I/O delay
	outb(PIC2_DATA, 0x28);              // Remap Slave PIC (IRQ 8..15) to start at vector 40 (0x28)
	io_wait();                          // Short I/O delay

	/* ICW3: Tell Master and Slave how they are physically wired together */
	outb(PIC1_DATA, 0x04);              // Tell Master PIC that Slave PIC is connected on IRQ2 (bit 2 = 0x04)
	io_wait();                          // Short I/O delay
	outb(PIC2_DATA, 0x02);              // Tell Slave PIC its cascade identity number is 2
	io_wait();                          // Short I/O delay

	/* ICW4: Configure operating mode */
	outb(PIC1_DATA, 0x01);              // Set Master PIC to standard 8086/88 PC mode
	io_wait();                          // Short I/O delay
	outb(PIC2_DATA, 0x01);              // Set Slave PIC to standard 8086/88 PC mode
	io_wait();                          // Short I/O delay

	/* Set initial Interrupt Masks (1 = muted/masked, 0 = enabled/unmasked) */
	outb(PIC1_DATA, 0xFB);              // Mask all Master IRQs except bit 2 (IRQ2 cascade line)
	outb(PIC2_DATA, 0xFF);              // Mask all 8 Slave IRQs until drivers enable them
}

/* Acknowledge completion of an IRQ so the PIC will allow the next interrupt */
void pic_send_eoi(uint8_t irq) {
	if (irq >= 8) {                     // If IRQ came from Slave PIC (IRQ 8..15)
		outb(PIC2_COMMAND, PIC_EOI);    // Send End-Of-Interrupt (0x20) to Slave PIC first
	}
	outb(PIC1_COMMAND, PIC_EOI);        // Always send End-Of-Interrupt (0x20) to Master PIC
}

/* Mute (disable) a specific hardware IRQ line (0..15) */
void pic_set_mask(uint8_t irq_line) {
	uint16_t port;                      // Will hold Master or Slave data port address
	uint8_t value;                      // Will hold updated 8-bit interrupt mask

	if (irq_line < 8) {                 // Check if IRQ belongs to Master PIC (0..7)
		port = PIC1_DATA;               // Select Master PIC data port (0x21)
	} else {                            // Otherwise IRQ belongs to Slave PIC (8..15)
		port = PIC2_DATA;               // Select Slave PIC data port (0xA1)
		irq_line -= 8;                  // Convert IRQ 8..15 into bit index 0..7
	}
	value = (uint8_t)(inb(port) | (1 << irq_line)); // Read current mask and set that IRQ's bit to 1 (muted)
	outb(port, value);                  // Write updated mask back to PIC
}

/* Unmute (enable) a specific hardware IRQ line (0..15) */
void pic_clear_mask(uint8_t irq_line) {
	uint16_t port;                      // Will hold Master or Slave data port address
	uint8_t value;                      // Will hold updated 8-bit interrupt mask

	if (irq_line < 8) {                 // Check if IRQ belongs to Master PIC (0..7)
		port = PIC1_DATA;               // Select Master PIC data port (0x21)
	} else {                            // Otherwise IRQ belongs to Slave PIC (8..15)
		port = PIC2_DATA;               // Select Slave PIC data port (0xA1)
		irq_line -= 8;                  // Convert IRQ 8..15 into bit index 0..7
	}
	value = (uint8_t)(inb(port) & ~(1 << irq_line)); // Read current mask and clear that IRQ's bit to 0 (active)
	outb(port, value);                  // Write updated mask back to PIC
}
