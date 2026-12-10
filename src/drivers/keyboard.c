#include "drivers/keyboard.h"
#include "drivers/timer.h"
#include "drivers/vga.h"
#include "cpu/idt.h"
#include "cpu/pic.h"
#include "common/io.h"
#include "common/types.h"

#define KBD_DATA_PORT     0x60
#define KBD_STATUS_PORT   0x64

#define SC_LSHIFT_PRESS   0x2A
#define SC_RSHIFT_PRESS   0x36
#define SC_LSHIFT_RELEASE 0xAA
#define SC_RSHIFT_RELEASE 0xB6
#define SC_CAPSLOCK       0x3A
#define SC_F1             0x3B
#define SC_EXTENDED       0xE0

static int shift_held    = 0;
static int caps_lock     = 0;
static int extended_code = 0;

static const char scancode_to_ascii[128] = {
	0,   27,  '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', '\b',
	'\t','q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']', '\n',
	0,   'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', '\'','`',
	0,   '\\','z', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '/', 0,
	'*', 0,   ' ', 0,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	0, 0,
	'7', '8', '9', '-', '4', '5', '6', '+', '1', '2', '3', '0', '.',
	0, 0, 0, 0, 0
};

static const char scancode_to_ascii_shift[128] = {
	0,   27,  '!', '@', '#', '$', '%', '^', '&', '*', '(', ')', '_', '+', '\b',
	'\t','Q', 'W', 'E', 'R', 'T', 'Y', 'U', 'I', 'O', 'P', '{', '}', '\n',
	0,   'A', 'S', 'D', 'F', 'G', 'H', 'J', 'K', 'L', ':', '"', '~',
	0,   '|', 'Z', 'X', 'C', 'V', 'B', 'N', 'M', '<', '>', '?', 0,
	'*', 0,   ' ', 0,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	0, 0,
	'7', '8', '9', '-', '4', '5', '6', '+', '1', '2', '3', '0', '.',
	0, 0, 0, 0, 0
};

static char apply_caps_lock(char c, int use_upper) {
	if (c >= 'a' && c <= 'z' && use_upper) {
		return (char)(c - 'a' + 'A');
	}
	if (c >= 'A' && c <= 'Z' && !use_upper) {
		return (char)(c - 'A' + 'a');
	}
	return c;
}

static void keyboard_callback(registers_t* regs) {
	(void)regs;
	uint8_t scancode = inb(KBD_DATA_PORT);

	if (scancode == SC_EXTENDED) {
		extended_code = 1;
		return;
	}
	if (extended_code) {
		extended_code = 0;
		return;
	}

	if (scancode == SC_LSHIFT_PRESS || scancode == SC_RSHIFT_PRESS) {
		shift_held = 1;
		return;
	}
	if (scancode == SC_LSHIFT_RELEASE || scancode == SC_RSHIFT_RELEASE) {
		shift_held = 0;
		return;
	}

	if (scancode & 0x80) {
		return;
	}

	if (scancode == SC_CAPSLOCK) {
		caps_lock = !caps_lock;
		return;
	}

	if (scancode == SC_F1) {
		vga_write_color("\n[PIT] Uptime: ", VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
		vga_write_dec((int)timer_get_seconds());
		vga_write("s (");
		vga_write_dec((int)timer_get_ticks());
		vga_write(" ticks @ 100Hz)\nTestOS> ");
		return;
	}

	if (scancode < 128) {
		char ch = shift_held ? scancode_to_ascii_shift[scancode]
		                     : scancode_to_ascii[scancode];
		if (ch != 0) {
			if ((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z')) {
				int use_upper = shift_held ^ caps_lock;
				ch = apply_caps_lock(ch, use_upper);
			}
			vga_putchar(ch);
			if (ch == '\n') {
				vga_write("TestOS> ");
			}
		}
	}
}

void keyboard_init(void) {
	while (inb(KBD_STATUS_PORT) & 0x01) {
		(void)inb(KBD_DATA_PORT);
	}

	idt_register_irq_handler(1, keyboard_callback);
	pic_clear_mask(1);
}
