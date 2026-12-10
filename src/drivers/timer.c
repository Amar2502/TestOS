#include "drivers/timer.h"
#include "cpu/idt.h"
#include "cpu/pic.h"
#include "common/io.h"

static volatile uint32_t timer_ticks = 0;
static uint32_t timer_frequency = 100;

static void timer_callback(registers_t* regs) {
	(void)regs;
	timer_ticks++;
}

void timer_init(uint32_t frequency_hz) {
	if (frequency_hz == 0) {
		frequency_hz = 100;
	}
	timer_frequency = frequency_hz;

	uint32_t divisor = PIT_BASE_FREQ / frequency_hz;
	if (divisor > 65535) {
		divisor = 65535;
	}

	/* Command byte 0x36: Channel 0, Access lo/hi byte, Mode 3 (Square Wave), Binary */
	outb(0x43, 0x36);

	/* Send divisor low byte then high byte to Channel 0 data port (0x40) */
	outb(0x40, (uint8_t)(divisor & 0xFF));
	outb(0x40, (uint8_t)((divisor >> 8) & 0xFF));

	idt_register_irq_handler(0, timer_callback);
	pic_clear_mask(0);
}

uint32_t timer_get_ticks(void) {
	return timer_ticks;
}

uint32_t timer_get_seconds(void) {
	return timer_ticks / timer_frequency;
}
