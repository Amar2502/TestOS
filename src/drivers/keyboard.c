#include "drivers/keyboard.h"
#include "cpu/idt.h"
#include "cpu/pic.h"
#include "common/io.h"
#include "common/types.h"

#define KBD_DATA_PORT     0x60
#define KBD_STATUS_PORT   0x64
#define KBD_BUFFER_SIZE   256

#define SC_LCTRL_PRESS    0x1D
#define SC_LCTRL_RELEASE  0x9D
#define SC_LSHIFT_PRESS   0x2A
#define SC_RSHIFT_PRESS   0x36
#define SC_LSHIFT_RELEASE 0xAA
#define SC_RSHIFT_RELEASE 0xB6
#define SC_CAPSLOCK       0x3A
#define SC_EXTENDED       0xE0

static int shift_held    = 0;
static int ctrl_held     = 0;
static int caps_lock     = 0;
static int extended_code = 0;

/* Producer-consumer circular ring buffer (IRQ1 writes to head, shell reads from tail) */
static volatile char    key_buffer[KBD_BUFFER_SIZE];
static volatile uint8_t key_head = 0;
static volatile uint8_t key_tail = 0;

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

static void buffer_push(char c) {
	uint8_t next_head = (uint8_t)(key_head + 1);
	if (next_head != key_tail) {
		key_buffer[key_head] = c;
		key_head = next_head;
	}
}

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

	if (scancode == SC_LCTRL_PRESS) {
		ctrl_held = 1;
		return;
	}
	if (scancode == SC_LCTRL_RELEASE) {
		ctrl_held = 0;
		return;
	}

	if (scancode & 0x80) {
		return;
	}

	if (scancode == SC_CAPSLOCK) {
		caps_lock = !caps_lock;
		return;
	}

	if (scancode < 128) {
		char ch = shift_held ? scancode_to_ascii_shift[scancode]
		                     : scancode_to_ascii[scancode];
		if (ch != 0) {
			/* Support Ctrl+L (0x0C) to clear screen */
			if (ctrl_held && (ch == 'l' || ch == 'L')) {
				buffer_push('\x0C');
				return;
			}
			if ((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z')) {
				int use_upper = shift_held ^ caps_lock;
				ch = apply_caps_lock(ch, use_upper);
			}
			buffer_push(ch);
		}
	}
}

void keyboard_init(void) {
	while (inb(KBD_STATUS_PORT) & 0x01) {
		(void)inb(KBD_DATA_PORT);
	}

	key_head = 0;
	key_tail = 0;

	idt_register_irq_handler(1, keyboard_callback);
	pic_clear_mask(1);
}

int keyboard_has_char(void) {
	return key_head != key_tail;
}

char keyboard_getchar(void) {
	if (key_head == key_tail) {
		return 0;
	}
	char ch = key_buffer[key_tail];
	key_tail = (uint8_t)(key_tail + 1);
	return ch;
}
