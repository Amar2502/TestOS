#include "drivers/vga.h"
#include "common/io.h"

static volatile char* vga_buffer = (volatile char*)0xB8000;
static int cursor_x = 0;
static int cursor_y = 0;
static uint8_t terminal_color = 0x0F;

static inline uint8_t vga_entry_color(enum vga_color fg, enum vga_color bg) {
	return (uint8_t)(fg | (bg << 4));
}

static void vga_update_cursor(int x, int y) {
	uint16_t position = (uint16_t)(y * VGA_WIDTH + x);

	outb(0x3D4, 0x0F);
	outb(0x3D5, (uint8_t)(position & 0xFF));

	outb(0x3D4, 0x0E);
	outb(0x3D5, (uint8_t)((position >> 8) & 0xFF));
}

static void vga_scroll(void) {
	for (int y = 0; y < VGA_HEIGHT - 1; y++) {
		for (int x = 0; x < VGA_WIDTH; x++) {
			int dest_index = (y * VGA_WIDTH + x) * 2;
			int src_index  = ((y + 1) * VGA_WIDTH + x) * 2;

			vga_buffer[dest_index]     = vga_buffer[src_index];
			vga_buffer[dest_index + 1] = vga_buffer[src_index + 1];
		}
	}

	int last_row_start = (VGA_HEIGHT - 1) * VGA_WIDTH * 2;
	for (int x = 0; x < VGA_WIDTH; x++) {
		vga_buffer[last_row_start + (x * 2)]     = ' ';
		vga_buffer[last_row_start + (x * 2) + 1] = terminal_color;
	}

	cursor_y = VGA_HEIGHT - 1;
}

void vga_init(void) {
	vga_set_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK);
	vga_clear();
}

void vga_clear(void) {
	int total_bytes = VGA_WIDTH * VGA_HEIGHT * 2;
	for (int i = 0; i < total_bytes; i += 2) {
		vga_buffer[i]     = ' ';
		vga_buffer[i + 1] = terminal_color;
	}
	cursor_x = 0;
	cursor_y = 0;
	vga_update_cursor(0, 0);
}

void vga_set_color(enum vga_color fg, enum vga_color bg) {
	terminal_color = vga_entry_color(fg, bg);
}

void vga_putchar(char c) {
	if (c == '\n') {
		cursor_x = 0;
		cursor_y++;
	} else if (c == '\r') {
		cursor_x = 0;
	} else if (c == '\t') {
		cursor_x = (cursor_x + 4) & ~3;
	} else if (c == '\b') {
		if (cursor_x > 0) {
			cursor_x--;
			int index = (cursor_y * VGA_WIDTH + cursor_x) * 2;
			vga_buffer[index]     = ' ';
			vga_buffer[index + 1] = terminal_color;
		} else if (cursor_y > 0) {
			cursor_y--;
			cursor_x = VGA_WIDTH - 1;
			int index = (cursor_y * VGA_WIDTH + cursor_x) * 2;
			vga_buffer[index]     = ' ';
			vga_buffer[index + 1] = terminal_color;
		}
	} else {
		int index = (cursor_y * VGA_WIDTH + cursor_x) * 2;
		vga_buffer[index]     = c;
		vga_buffer[index + 1] = terminal_color;
		cursor_x++;
	}

	if (cursor_x >= VGA_WIDTH) {
		cursor_x = 0;
		cursor_y++;
	}

	if (cursor_y >= VGA_HEIGHT) {
		vga_scroll();
	}

	vga_update_cursor(cursor_x, cursor_y);
}

void vga_write(const char* str) {
	for (int i = 0; str[i] != '\0'; i++) {
		vga_putchar(str[i]);
	}
}

void vga_write_color(const char* str, enum vga_color fg, enum vga_color bg) {
	uint8_t saved = terminal_color;
	terminal_color = vga_entry_color(fg, bg);
	vga_write(str);
	terminal_color = saved;
}

void vga_write_dec(int num) {
	if (num == 0) {
		vga_putchar('0');
		return;
	}
	if (num < 0) {
		vga_putchar('-');
		num = -num;
	}
	char buf[12];
	int i = 0;
	while (num > 0) {
		buf[i++] = (char)((num % 10) + '0');
		num /= 10;
	}
	for (int j = i - 1; j >= 0; j--) {
		vga_putchar(buf[j]);
	}
}

void vga_write_hex(uint32_t num) {
	vga_write("0x");
	const char hex_digits[] = "0123456789ABCDEF";
	for (int i = 28; i >= 0; i -= 4) {
		vga_putchar(hex_digits[(num >> i) & 0xF]);
	}
}

void vga_log_ok(const char* message) {
	vga_write("[ ");
	vga_write_color("OK", VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK);
	vga_write(" ] ");
	vga_write(message);
	vga_putchar('\n');
}

void vga_log_info(const char* message) {
	vga_write("[");
	vga_write_color("INFO", VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK);
	vga_write("] ");
	vga_write(message);
	vga_putchar('\n');
}
