#ifndef DRIVERS_VGA_H
#define DRIVERS_VGA_H

#include "common/types.h"

#define VGA_WIDTH  80
#define VGA_HEIGHT 25

enum vga_color {
	VGA_COLOR_BLACK         = 0,
	VGA_COLOR_BLUE          = 1,
	VGA_COLOR_GREEN         = 2,
	VGA_COLOR_CYAN          = 3,
	VGA_COLOR_RED           = 4,
	VGA_COLOR_MAGENTA       = 5,
	VGA_COLOR_BROWN         = 6,
	VGA_COLOR_LIGHT_GREY    = 7,
	VGA_COLOR_DARK_GREY     = 8,
	VGA_COLOR_LIGHT_BLUE    = 9,
	VGA_COLOR_LIGHT_GREEN   = 10,
	VGA_COLOR_LIGHT_CYAN    = 11,
	VGA_COLOR_LIGHT_RED     = 12,
	VGA_COLOR_LIGHT_MAGENTA = 13,
	VGA_COLOR_LIGHT_BROWN   = 14,
	VGA_COLOR_YELLOW        = 14,
	VGA_COLOR_WHITE         = 15,
};

void vga_init(void);
void vga_clear(void);
void vga_set_color(enum vga_color fg, enum vga_color bg);
void vga_putchar(char c);
void vga_write(const char* str);
void vga_write_color(const char* str, enum vga_color fg, enum vga_color bg);
void vga_write_dec(int num);
void vga_write_hex(uint32_t num);
void vga_log_ok(const char* message);
void vga_log_info(const char* message);

#endif
