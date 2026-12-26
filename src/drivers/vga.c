#include "drivers/vga.h"                // Include VGA constants, colors, and function prototypes
#include "common/io.h"                  // Include outb() to talk to VGA hardware cursor ports

static volatile char* vga_buffer = (volatile char*)0xB8000; // Physical RAM address of VGA Text Mode buffer
static int cursor_x = 0;                // Current horizontal column (0..79)
static int cursor_y = 0;                // Current vertical row (0..24)
static uint8_t terminal_color = 0x0F;   // Current color byte (0x0F = Bright White text on Black bg)

/* Combine 4-bit foreground color and 4-bit background color into 1 byte */
static inline uint8_t vga_entry_color(enum vga_color fg, enum vga_color bg) {
	return (uint8_t)(fg | (bg << 4));   // Low 4 bits = fg, high 4 bits = bg
}

/* Tell the VGA hardware CRTC chip where to draw the blinking underline cursor */
static void vga_update_cursor(int x, int y) {
	uint16_t position = (uint16_t)(y * VGA_WIDTH + x); // Convert (x, y) into linear cell index (0..1999)

	outb(0x3D4, 0x0F);                                 // Select VGA register 0x0F (Cursor Location Low byte)
	outb(0x3D5, (uint8_t)(position & 0xFF));           // Send lower 8 bits of cursor position

	outb(0x3D4, 0x0E);                                 // Select VGA register 0x0E (Cursor Location High byte)
	outb(0x3D5, (uint8_t)((position >> 8) & 0xFF));    // Send upper 8 bits of cursor position
}

/* Scroll the entire screen upward by 1 row when text reaches past the bottom */
static void vga_scroll(void) {
	for (int y = 0; y < VGA_HEIGHT - 1; y++) {         // Loop through rows 0..23
		for (int x = 0; x < VGA_WIDTH; x++) {          // Loop through all 80 columns in each row
			int dest_index = (y * VGA_WIDTH + x) * 2;       // Byte offset in target row `y`
			int src_index  = ((y + 1) * VGA_WIDTH + x) * 2; // Byte offset in row below (`y + 1`)

			vga_buffer[dest_index]     = vga_buffer[src_index];     // Copy character ASCII byte up
			vga_buffer[dest_index + 1] = vga_buffer[src_index + 1]; // Copy color attribute byte up
		}
	}

	int last_row_start = (VGA_HEIGHT - 1) * VGA_WIDTH * 2; // Byte offset where bottom row (row 24) starts
	for (int x = 0; x < VGA_WIDTH; x++) {                  // Loop through all 80 cells of bottom row
		vga_buffer[last_row_start + (x * 2)]     = ' ';            // Fill character byte with space
		vga_buffer[last_row_start + (x * 2) + 1] = terminal_color; // Apply active background/text color
	}

	cursor_y = VGA_HEIGHT - 1;                             // Keep cursor on the bottom row (row 24)
}

/* Initialize VGA driver with default White-on-Black colors and a clean screen */
void vga_init(void) {
	vga_set_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK);   // Set default terminal color (White on Black)
	vga_clear();                                       // Clear any leftover BIOS/bootloader text
}

/* Fill all 2,000 screen cells with spaces and reset cursor to top-left (0, 0) */
void vga_clear(void) {
	int total_bytes = VGA_WIDTH * VGA_HEIGHT * 2;      // 80 * 25 * 2 = 4,000 bytes in VGA buffer
	for (int i = 0; i < total_bytes; i += 2) {         // Step by 2 bytes (1 cell at a time)
		vga_buffer[i]     = ' ';                       // Write ASCII space character
		vga_buffer[i + 1] = terminal_color;            // Write current color attribute
	}
	cursor_x = 0;                                      // Reset column to 0
	cursor_y = 0;                                      // Reset row to 0
	vga_update_cursor(0, 0);                           // Sync hardware blinking cursor to (0, 0)
}

/* Change active foreground and background colors for future prints */
void vga_set_color(enum vga_color fg, enum vga_color bg) {
	terminal_color = vga_entry_color(fg, bg);          // Pack fg and bg into 1 color byte
}

/* Print one character to the screen, handling control codes and auto-scrolling */
void vga_putchar(char c) {
	if (c == '\n') {                                   // Newline character
		cursor_x = 0;                                  // Return to start of line
		cursor_y++;                                    // Move down one row
	} else if (c == '\r') {                            // Carriage return character
		cursor_x = 0;                                  // Move back to column 0 on same row
	} else if (c == '\t') {                            // Tab character
		cursor_x = (cursor_x + 4) & ~3;                // Advance cursor to next multiple of 4
	} else if (c == '\b') {                            // Backspace character
		if (cursor_x > 0) {                            // If not at left edge of row
			cursor_x--;                                // Step cursor 1 column left
			int index = (cursor_y * VGA_WIDTH + cursor_x) * 2; // Compute VGA byte offset
			vga_buffer[index]     = ' ';               // Erase character by writing space
			vga_buffer[index + 1] = terminal_color;    // Apply current color attribute
		} else if (cursor_y > 0) {                     // If at column 0 and not on top row
			cursor_y--;                                // Move up to previous row
			cursor_x = VGA_WIDTH - 1;                  // Jump to last column (79)
			int index = (cursor_y * VGA_WIDTH + cursor_x) * 2; // Compute VGA byte offset
			vga_buffer[index]     = ' ';               // Erase last character of previous row
			vga_buffer[index + 1] = terminal_color;    // Apply current color attribute
		}
	} else {                                           // Regular printable character
		int index = (cursor_y * VGA_WIDTH + cursor_x) * 2; // Compute VGA byte offset (2 bytes/cell)
		vga_buffer[index]     = c;                     // Write ASCII character byte
		vga_buffer[index + 1] = terminal_color;        // Write color attribute byte
		cursor_x++;                                    // Advance cursor 1 column right
	}

	if (cursor_x >= VGA_WIDTH) {                       // If cursor moved past column 79
		cursor_x = 0;                                  // Wrap around to column 0
		cursor_y++;                                    // Advance to next row
	}

	if (cursor_y >= VGA_HEIGHT) {                      // If cursor moved past row 24
		vga_scroll();                                  // Scroll screen contents up by 1 line
	}

	vga_update_cursor(cursor_x, cursor_y);             // Move hardware blinking cursor to new (x, y)
}

/* Print a null-terminated C string character by character */
void vga_write(const char* str) {
	for (int i = 0; str[i] != '\0'; i++) {             // Loop until null terminator '\0'
		vga_putchar(str[i]);                           // Print current character
	}
}

/* Print a string in custom colors, then restore the previous terminal color */
void vga_write_color(const char* str, enum vga_color fg, enum vga_color bg) {
	uint8_t saved = terminal_color;                    // Save active terminal color
	terminal_color = vga_entry_color(fg, bg);          // Switch temporarily to custom color
	vga_write(str);                                    // Print the string
	terminal_color = saved;                            // Restore original color
}

/* Convert a signed integer to decimal text and print it */
void vga_write_dec(int num) {
	if (num == 0) {                                    // Handle zero as a special case
		vga_putchar('0');                              // Print '0' directly
		return;                                        // Exit early
	}
	if (num < 0) {                                     // Handle negative numbers
		vga_putchar('-');                              // Print minus sign
		num = -num;                                    // Make number positive for digit extraction
	}
	char buf[12];                                      // Buffer to hold digits in reverse order
	int i = 0;                                         // Digit count index
	while (num > 0) {                                  // Extract digits from least-significant to most
		buf[i++] = (char)((num % 10) + '0');           // Convert digit (0..9) to ASCII ('0'..'9')
		num /= 10;                                     // Drop last digit
	}
	for (int j = i - 1; j >= 0; j--) {                 // Print digits backward (most-significant first)
		vga_putchar(buf[j]);                           // Print single digit
	}
}

/* Print a 32-bit unsigned integer as 8 uppercase hex digits (e.g., 0x00100000) */
void vga_write_hex(uint32_t num) {
	vga_write("0x");                                   // Print standard hex prefix
	const char hex_digits[] = "0123456789ABCDEF";      // Lookup table for hex nibbles (0..15)
	for (int i = 28; i >= 0; i -= 4) {                 // Loop over all 8 4-bit nibbles from top to bottom
		vga_putchar(hex_digits[(num >> i) & 0xF]);     // Shift nibble into lowest 4 bits and print char
	}
}

/* Print a formatted boot log line with a green [ OK ] badge */
void vga_log_ok(const char* message) {
	vga_write("[ ");                                   // Print opening bracket
	vga_write_color("OK", VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK); // Print green "OK"
	vga_write(" ] ");                                  // Print closing bracket
	vga_write(message);                                // Print status message
	vga_putchar('\n');                                 // End with newline
}

/* Print a formatted log line with a cyan [INFO] badge */
void vga_log_info(const char* message) {
	vga_write("[");                                    // Print opening bracket
	vga_write_color("INFO", VGA_COLOR_LIGHT_CYAN, VGA_COLOR_BLACK); // Print cyan "INFO"
	vga_write("] ");                                   // Print closing bracket
	vga_write(message);                                // Print info message
	vga_putchar('\n');                                 // End with newline
}
