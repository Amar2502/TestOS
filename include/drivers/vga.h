#ifndef DRIVERS_VGA_H           // Prevent multiple inclusion of vga.h
#define DRIVERS_VGA_H           // Mark DRIVERS_VGA_H as defined

#include "common/types.h"       // Include uint32_t type

#define VGA_WIDTH  80           // Standard VGA text screen has 80 character columns
#define VGA_HEIGHT 25           // Standard VGA text screen has 25 character rows

/* The 16 standard hardware colors available in VGA Text Mode */
enum vga_color {
	VGA_COLOR_BLACK         = 0,   // Color code 0: Black
	VGA_COLOR_BLUE          = 1,   // Color code 1: Dark Blue
	VGA_COLOR_GREEN         = 2,   // Color code 2: Dark Green
	VGA_COLOR_CYAN          = 3,   // Color code 3: Dark Cyan
	VGA_COLOR_RED           = 4,   // Color code 4: Dark Red
	VGA_COLOR_MAGENTA       = 5,   // Color code 5: Dark Magenta
	VGA_COLOR_BROWN         = 6,   // Color code 6: Brown / Dark Yellow
	VGA_COLOR_LIGHT_GREY    = 7,   // Color code 7: Light Grey
	VGA_COLOR_DARK_GREY     = 8,   // Color code 8: Dark Grey
	VGA_COLOR_LIGHT_BLUE    = 9,   // Color code 9: Bright Blue
	VGA_COLOR_LIGHT_GREEN   = 10,  // Color code 10: Bright Green
	VGA_COLOR_LIGHT_CYAN    = 11,  // Color code 11: Bright Cyan
	VGA_COLOR_LIGHT_RED     = 12,  // Color code 12: Bright Red
	VGA_COLOR_LIGHT_MAGENTA = 13,  // Color code 13: Bright Magenta
	VGA_COLOR_LIGHT_BROWN   = 14,  // Color code 14: Yellow (Light Brown)
	VGA_COLOR_YELLOW        = 14,  // Alias for color code 14 (Yellow)
	VGA_COLOR_WHITE         = 15,  // Color code 15: Bright White
};

void vga_init(void);                                                    // Reset colors and clear screen
void vga_clear(void);                                                   // Wipe entire screen and move cursor to (0,0)
void vga_set_color(enum vga_color fg, enum vga_color bg);               // Set active text & background colors
void vga_putchar(char c);                                               // Print a single character at cursor
void vga_write(const char* str);                                        // Print a null-terminated text string
void vga_write_color(const char* str, enum vga_color fg, enum vga_color bg); // Temporarily print text in custom colors
void vga_write_dec(int num);                                            // Print a signed decimal integer
void vga_write_hex(uint32_t num);                                       // Print a 32-bit value in hex (0x...)
void vga_log_ok(const char* message);                                   // Print a green "[ OK ] message" boot log
void vga_log_info(const char* message);                                 // Print a cyan "[INFO] message" log

#endif                          // End of DRIVERS_VGA_H header guard
