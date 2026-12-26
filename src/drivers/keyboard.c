#include "drivers/keyboard.h"           // Include keyboard_init, keyboard_has_char, keyboard_getchar
#include "cpu/idt.h"                    // Include idt_register_irq_handler()
#include "cpu/pic.h"                    // Include pic_clear_mask() to unmute IRQ 1
#include "common/io.h"                  // Include inb() to read PS/2 hardware ports
#include "common/types.h"               // Include uint8_t type

#define KBD_DATA_PORT     0x60          // PS/2 keyboard data port (holds incoming scancodes)
#define KBD_STATUS_PORT   0x64          // PS/2 controller status port (bit 0 = data ready)
#define KBD_BUFFER_SIZE   256           // Capacity of ring buffer (matches uint8_t wrap 0..255)

#define SC_LCTRL_PRESS    0x1D          // Scancode when Left Ctrl is pressed
#define SC_LCTRL_RELEASE  0x9D          // Scancode when Left Ctrl is released (0x1D | 0x80)
#define SC_LSHIFT_PRESS   0x2A          // Scancode when Left Shift is pressed
#define SC_RSHIFT_PRESS   0x36          // Scancode when Right Shift is pressed
#define SC_LSHIFT_RELEASE 0xAA          // Scancode when Left Shift is released (0x2A | 0x80)
#define SC_RSHIFT_RELEASE 0xB6          // Scancode when Right Shift is released (0x36 | 0x80)
#define SC_CAPSLOCK       0x3A          // Scancode when Caps Lock is pressed
#define SC_EXTENDED       0xE0          // Prefix byte sent before extended keys (arrows, etc.)

static int shift_held    = 0;           // 1 while either Shift key is held down, else 0
static int ctrl_held     = 0;           // 1 while Left Ctrl is held down, else 0
static int caps_lock     = 0;           // Toggles between 0 (off) and 1 (on) on Caps Lock press
static int extended_code = 0;           // 1 if the previous byte was 0xE0 extended prefix

/* Circular ring buffer shared between IRQ 1 (producer) and Shell (consumer) */
static volatile char    key_buffer[KBD_BUFFER_SIZE]; // Stores decoded ASCII characters
static volatile uint8_t key_head = 0;                // Write index updated by IRQ 1
static volatile uint8_t key_tail = 0;                // Read index updated by shell

/* US QWERTY Scancode Set 1 -> ASCII lookup table (when Shift is NOT pressed) */
static const char scancode_to_ascii[128] = {
	0,   27,  '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', '\b', // 0x00..0x0E (Esc..Backspace)
	'\t','q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']', '\n',      // 0x0F..0x1C (Tab..Enter)
	0,   'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', '\'','`',            // 0x1D..0x29 (LCtrl..Backtick)
	0,   '\\','z', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '/', 0,              // 0x2A..0x36 (LShift..RShift)
	'*', 0,   ' ', 0,                                                           // 0x37..0x3A (Keypad*..CapsLock)
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0,                                               // 0x3B..0x44 (F1..F10)
	0, 0,                                                                       // 0x45..0x46 (NumLock, ScrollLock)
	'7', '8', '9', '-', '4', '5', '6', '+', '1', '2', '3', '0', '.',            // 0x47..0x53 (Keypad digits)
	0, 0, 0, 0, 0                                                               // 0x54..0x58 (Unused / F11 / F12)
};

/* US QWERTY Scancode Set 1 -> ASCII lookup table (when Shift IS pressed) */
static const char scancode_to_ascii_shift[128] = {
	0,   27,  '!', '@', '#', '$', '%', '^', '&', '*', '(', ')', '_', '+', '\b', // 0x00..0x0E (Shifted numbers)
	'\t','Q', 'W', 'E', 'R', 'T', 'Y', 'U', 'I', 'O', 'P', '{', '}', '\n',      // 0x0F..0x1C (Uppercase QWERTY)
	0,   'A', 'S', 'D', 'F', 'G', 'H', 'J', 'K', 'L', ':', '"', '~',            // 0x1D..0x29 (Uppercase ASDF..)
	0,   '|', 'Z', 'X', 'C', 'V', 'B', 'N', 'M', '<', '>', '?', 0,              // 0x2A..0x36 (Uppercase ZXCV..)
	'*', 0,   ' ', 0,                                                           // 0x37..0x3A
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0,                                               // 0x3B..0x44
	0, 0,                                                                       // 0x45..0x46
	'7', '8', '9', '-', '4', '5', '6', '+', '1', '2', '3', '0', '.',            // 0x47..0x53
	0, 0, 0, 0, 0                                                               // 0x54..0x58
};

/* Push one decoded character into the ring buffer (drops safely if full) */
static void buffer_push(char c) {
	uint8_t next_head = (uint8_t)(key_head + 1); // Next index (automatically wraps 255 -> 0)
	if (next_head != key_tail) {                 // Check that buffer is not completely full
		key_buffer[key_head] = c;                // Store character at current head slot
		key_head = next_head;                    // Advance head index
	}
}

/* Force letter `c` to uppercase if `use_upper` is true, or lowercase if false */
static char apply_caps_lock(char c, int use_upper) {
	if (c >= 'a' && c <= 'z' && use_upper) {     // Lowercase letter that needs to be uppercase
		return (char)(c - 'a' + 'A');            // Convert ASCII lowercase to uppercase
	}
	if (c >= 'A' && c <= 'Z' && !use_upper) {    // Uppercase letter that needs to be lowercase
		return (char)(c - 'A' + 'a');            // Convert ASCII uppercase to lowercase
	}
	return c;                                    // Return character unchanged
}

/* Interrupt handler called automatically on every PS/2 keyboard event (IRQ 1) */
static void keyboard_callback(registers_t* regs) {
	(void)regs;                                  // Unused parameter
	uint8_t scancode = inb(KBD_DATA_PORT);       // Read 1-byte scancode from port 0x60 (clears buffer)

	if (scancode == SC_EXTENDED) {               // Is this the 0xE0 prefix for an extended key?
		extended_code = 1;                       // Remember to skip the next scancode byte
		return;                                  // Wait for next byte
	}
	if (extended_code) {                         // If this byte follows an 0xE0 prefix
		extended_code = 0;                       // Reset extended flag
		return;                                  // Ignore extended keys (e.g. arrow keys) for now
	}

	if (scancode == SC_LSHIFT_PRESS || scancode == SC_RSHIFT_PRESS) { // Shift key pressed
		shift_held = 1;                          // Mark Shift as held down
		return;                                  // Done with this event
	}
	if (scancode == SC_LSHIFT_RELEASE || scancode == SC_RSHIFT_RELEASE) { // Shift key released
		shift_held = 0;                          // Mark Shift as released
		return;                                  // Done with this event
	}

	if (scancode == SC_LCTRL_PRESS) {            // Left Ctrl key pressed
		ctrl_held = 1;                           // Mark Ctrl as held down
		return;                                  // Done with this event
	}
	if (scancode == SC_LCTRL_RELEASE) {          // Left Ctrl key released
		ctrl_held = 0;                           // Mark Ctrl as released
		return;                                  // Done with this event
	}

	if (scancode & 0x80) {                       // Bit 7 set means another key was released (break code)
		return;                                  // Ignore key-release events
	}

	if (scancode == SC_CAPSLOCK) {               // Caps Lock key pressed
		caps_lock = !caps_lock;                  // Toggle Caps Lock state (0 <-> 1)
		return;                                  // Done with this event
	}

	if (scancode < 128) {                        // Ensure scancode fits inside our 128-entry table
		char ch = shift_held ? scancode_to_ascii_shift[scancode] // Pick shifted character
		                     : scancode_to_ascii[scancode];      // Or pick unshifted character
		if (ch != 0) {                           // Only process keys that map to a valid character
			if (ctrl_held && (ch == 'l' || ch == 'L')) { // Detect Ctrl+L shortcut
				buffer_push('\x0C');             // Push Form-Feed (0x0C) to tell shell to clear screen
				return;                          // Done
			}
			if ((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z')) { // If key is an alphabet letter
				int use_upper = shift_held ^ caps_lock; // Uppercase if Shift XOR Caps Lock is active
				ch = apply_caps_lock(ch, use_upper);    // Adjust letter case accordingly
			}
			buffer_push(ch);                     // Push final ASCII char into the ring buffer
		}
	}
}

/* Flush stale PS/2 controller bytes, reset buffer, and enable IRQ 1 */
void keyboard_init(void) {
	while (inb(KBD_STATUS_PORT) & 0x01) {        // While bit 0 of status port 0x64 says data is waiting
		(void)inb(KBD_DATA_PORT);                // Read and discard leftover scancodes from boot
	}

	key_head = 0;                                // Reset ring buffer write index
	key_tail = 0;                                // Reset ring buffer read index

	idt_register_irq_handler(1, keyboard_callback); // Attach `keyboard_callback` to IRQ 1 (Vector 33)
	pic_clear_mask(1);                              // Unmask IRQ 1 on Master PIC so keypresses arrive
}

/* Return 1 if there is at least one unread character in the ring buffer */
int keyboard_has_char(void) {
	return key_head != key_tail;                 // Buffer is non-empty whenever head != tail
}

/* Remove and return the oldest character from the ring buffer (or 0 if empty) */
char keyboard_getchar(void) {
	if (key_head == key_tail) {                  // Check if ring buffer is empty
		return 0;                                // Nothing to read
	}
	char ch = key_buffer[key_tail];              // Read character at tail position
	key_tail = (uint8_t)(key_tail + 1);          // Advance tail index (wraps 255 -> 0)
	return ch;                                   // Return the character to caller
}
