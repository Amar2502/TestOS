#include "drivers/timer.h"              // Include PIT base frequency and timer prototypes
#include "cpu/idt.h"                    // Include idt_register_irq_handler()
#include "cpu/pic.h"                    // Include pic_clear_mask() to unmute IRQ 0
#include "common/io.h"                  // Include outb() to program PIT hardware ports

static volatile uint32_t timer_ticks = 0; // Total IRQ 0 ticks since boot (`volatile` because IRQ modifies it)
static uint32_t timer_frequency = 100;    // Configured ticks per second (default 100 Hz)

/* Interrupt handler called automatically on every IRQ 0 timer tick */
static void timer_callback(registers_t* regs) {
	(void)regs;                         // Unused parameter (silences compiler unused-parameter warning)
	timer_ticks++;                      // Increment global tick counter
}

/* Program the 8253/8254 PIT chip to tick at `frequency_hz` and enable IRQ 0 */
void timer_init(uint32_t frequency_hz) {
	if (frequency_hz == 0) {            // Guard against divide-by-zero if 0 is passed
		frequency_hz = 100;             // Default safely to 100 Hz
	}
	timer_frequency = frequency_hz;     // Save configured frequency for seconds calculation

	uint32_t divisor = PIT_BASE_FREQ / frequency_hz; // Compute 16-bit clock divisor (1,193,180 / Hz)
	if (divisor > 65535) {              // Clamp to max 16-bit unsigned integer value
		divisor = 65535;                // Max divisor (~18.2 Hz minimum rate)
	}

	/* Command 0x36: Channel 0 (bits 7-6=00), Lo/Hi byte access (5-4=11), Mode 3 square wave (3-1=011), Binary (0=0) */
	outb(0x43, 0x36);                   // Send mode command byte to PIT Mode/Command register (port 0x43)

	outb(0x40, (uint8_t)(divisor & 0xFF));        // Send low 8 bits of divisor to Channel 0 (port 0x40)
	outb(0x40, (uint8_t)((divisor >> 8) & 0xFF)); // Send high 8 bits of divisor to Channel 0 (port 0x40)

	idt_register_irq_handler(0, timer_callback);  // Hook `timer_callback` to hardware IRQ 0 (Vector 32)
	pic_clear_mask(0);                            // Unmask IRQ 0 on Master PIC so timer ticks start arriving
}

/* Return total number of timer ticks elapsed since boot */
uint32_t timer_get_ticks(void) {
	return timer_ticks;                 // Return current volatile tick count
}

/* Return total whole seconds elapsed since boot */
uint32_t timer_get_seconds(void) {
	return timer_ticks / timer_frequency; // Convert ticks to seconds (e.g. ticks / 100)
}
