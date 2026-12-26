#include "kernel/shell.h"               // Include shell_init() and shell_run() prototypes
#include "drivers/vga.h"                // Include VGA output and color functions
#include "drivers/timer.h"              // Include timer_get_seconds() and timer_get_ticks()
#include "drivers/keyboard.h"           // Include keyboard_has_char() and keyboard_getchar()
#include "common/string.h"              // Include strcmp(), strncmp(), memset()
#include "common/io.h"                  // Include inb(), outb(), outw() for reboot/exit
#include "common/types.h"               // Include size_t, uint8_t, uint32_t

#define SHELL_BUFFER_SIZE 256           // Maximum command length including null terminator

static char   cmd_buffer[SHELL_BUFFER_SIZE]; // Stores characters typed on the current line
static size_t cmd_len = 0;                   // Number of characters currently in `cmd_buffer`

/* Print the command prompt string */
static void shell_print_prompt(void) {
	vga_write("TestOS> ");              // Display prompt at current cursor position
}

/* Advance a string pointer past any leading spaces or tabs */
static const char* skip_spaces(const char* str) {
	while (*str == ' ' || *str == '\t') { // Repeat while current character is whitespace
		str++;                            // Move pointer forward by 1 character
	}
	return str;                           // Return pointer to first non-space character
}

/* Convert a color name string (e.g. "green") into a `vga_color` enum value */
static int parse_color_name(const char* name, enum vga_color* out_color) {
	if (strcmp(name, "black") == 0)   { *out_color = VGA_COLOR_BLACK; return 1; }      // Match "black"
	if (strcmp(name, "blue") == 0)    { *out_color = VGA_COLOR_BLUE; return 1; }       // Match "blue"
	if (strcmp(name, "green") == 0)   { *out_color = VGA_COLOR_GREEN; return 1; }      // Match "green"
	if (strcmp(name, "cyan") == 0)    { *out_color = VGA_COLOR_CYAN; return 1; }       // Match "cyan"
	if (strcmp(name, "red") == 0)     { *out_color = VGA_COLOR_RED; return 1; }        // Match "red"
	if (strcmp(name, "magenta") == 0) { *out_color = VGA_COLOR_MAGENTA; return 1; }    // Match "magenta"
	if (strcmp(name, "brown") == 0)   { *out_color = VGA_COLOR_BROWN; return 1; }      // Match "brown"
	if (strcmp(name, "grey") == 0)    { *out_color = VGA_COLOR_LIGHT_GREY; return 1; } // Match "grey"
	if (strcmp(name, "yellow") == 0)  { *out_color = VGA_COLOR_YELLOW; return 1; }     // Match "yellow"
	if (strcmp(name, "white") == 0)   { *out_color = VGA_COLOR_WHITE; return 1; }      // Match "white"
	return 0;                                                                          // Return 0 if unknown name
}

/* `help` command: Print a summary of every built-in shell command */
static void cmd_help(void) {
	vga_write("Available TestOS Shell Commands:\n");
	vga_write("  help            - Show this list of commands\n");
	vga_write("  clear           - Clear the terminal screen (or press Ctrl+L)\n");
	vga_write("  about           - Display kernel version and project info\n");
	vga_write("  uptime          - Show system uptime and PIT timer ticks\n");
	vga_write("  sysinfo         - Display memory map and hardware driver status\n");
	vga_write("  echo <text>     - Print text back to the console\n");
	vga_write("  color <fg> [bg] - Change terminal theme (e.g. color green black)\n");
	vga_write("  panic           - Trigger a test CPU exception (IDT Kernel Panic)\n");
	vga_write("  reboot          - Reboot the machine via 8042 PS/2 controller\n");
	vga_write("  halt            - Safely disable interrupts and halt the CPU\n");
	vga_write("  exit            - Power off and close QEMU (ACPI shutdown)\n");
}

/* `about` command: Display OS version, architecture, and implemented subsystems */
static void cmd_about(void) {
	vga_write("TestOS Miniature Kernel (v0.3 - Phase 3 Interactive Shell)\n");
	vga_write("Architecture : 32-bit x86 Protected Mode (Freestanding C + NASM)\n");
	vga_write("Subsystems   : Multiboot, GDT, IDT, 8259 PIC, 100Hz PIT, PS/2 KBD, VGA\n");
}

/* `uptime` command: Read elapsed time from the 100 Hz PIT timer driver */
static void cmd_uptime(void) {
	uint32_t seconds = timer_get_seconds(); // Get elapsed whole seconds
	uint32_t ticks   = timer_get_ticks();   // Get raw 10ms interrupt tick count

	vga_write("System Uptime : ");          // Print label
	vga_write_dec((int)seconds);            // Print seconds in decimal
	vga_write(" seconds (");                // Print unit
	vga_write_dec((int)ticks);              // Print raw tick count
	vga_write(" ticks @ 100 Hz)\n");        // Print timer frequency unit
}

/* `sysinfo` command: Print physical memory addresses and CPU/interrupt status */
static void cmd_sysinfo(void) {
	vga_write("TestOS Hardware & Memory Status:\n");
	vga_write("  Kernel Load Address : ");  // Print kernel RAM base label
	vga_write_hex(0x00100000);              // Print 1 MB physical address in hex
	vga_write(" (1 MB Extended Memory)\n"); // Describe region

	vga_write("  VGA Video Buffer    : ");  // Print VGA buffer label
	vga_write_hex(0x000B8000);              // Print 0xB8000 address in hex
	vga_write(" (");                        // Open resolution parentheses
	vga_write_dec(VGA_WIDTH);               // Print 80 columns
	vga_write("x");                         // Print separator
	vga_write_dec(VGA_HEIGHT);              // Print 25 rows
	vga_write(" Text Mode)\n");             // Close resolution label

	vga_write("  Privilege Level     : Ring 0 (Kernel Mode)\n"); // Show current x86 ring
	vga_write("  Interrupts          : Enabled (IDT 256 vectors, PIC remapped 32-47)\n"); // Show IRQ status
}

/* `color <fg> [bg]` command: Parse color names and update VGA terminal theme */
static void cmd_color(const char* args) {
	args = skip_spaces(args);               // Skip leading spaces before first argument
	if (*args == '\0') {                    // If no color arguments were given
		vga_write("Usage: color <fg> [bg]\n"); // Show command usage
		vga_write("Colors: black, blue, green, cyan, red, magenta, brown, grey, yellow, white\n"); // List options
		return;                             // Exit early
	}

	char fg_buf[16];                        // Buffer for foreground color name
	char bg_buf[16];                        // Buffer for optional background color name
	size_t i = 0;                           // Character copy index

	while (*args != '\0' && *args != ' ' && i < sizeof(fg_buf) - 1) { // Copy first word into fg_buf
		fg_buf[i++] = *args++;              // Copy character and advance pointers
	}
	fg_buf[i] = '\0';                       // Null-terminate foreground string

	enum vga_color fg = VGA_COLOR_WHITE;    // Default foreground color
	enum vga_color bg = VGA_COLOR_BLACK;    // Default background color (if omitted)

	if (!parse_color_name(fg_buf, &fg)) {   // Look up foreground color name
		vga_write("Unknown foreground color: "); // Report invalid name
		vga_write(fg_buf);                  // Echo bad input
		vga_putchar('\n');                  // Newline
		return;                             // Abort without changing color
	}

	args = skip_spaces(args);               // Skip spaces between <fg> and optional [bg]
	if (*args != '\0') {                    // If a second argument (background) was provided
		i = 0;                              // Reset copy index
		while (*args != '\0' && *args != ' ' && i < sizeof(bg_buf) - 1) { // Copy second word into bg_buf
			bg_buf[i++] = *args++;          // Copy character and advance pointers
		}
		bg_buf[i] = '\0';                   // Null-terminate background string

		if (!parse_color_name(bg_buf, &bg)) { // Look up background color name
			vga_write("Unknown background color: "); // Report invalid background name
			vga_write(bg_buf);              // Echo bad input
			vga_putchar('\n');              // Newline
			return;                         // Abort without changing color
		}
	}

	vga_set_color(fg, bg);                  // Apply new foreground/background theme
	vga_write("Terminal color updated.\n"); // Confirm change to user
}

/* `reboot` command: Reset the system using the 8042 PS/2 keyboard controller */
static void cmd_reboot(void) {
	vga_write("Rebooting system...\n");     // Notify user
	uint8_t good = 0x02;                    // Bit 1 of port 0x64 indicates input buffer full
	while (good & 0x02) {                   // Wait until PS/2 controller is ready for a command
		good = inb(0x64);                   // Poll 8042 status register
	}
	outb(0x64, 0xFE);                       // Send 0xFE (Pulse CPU Reset Pin) command

	for (;;) {                              // Fallback loop if reset takes a moment
		__asm__ volatile ("hlt");           // Sleep while waiting for reboot
	}
}

/* `halt` command: Disable interrupts and stop the CPU cleanly */
static void cmd_halt(void) {
	vga_write("Halting CPU. It is now safe to close QEMU.\n"); // Notify user
	__asm__ volatile ("cli");               // Turn off hardware interrupts
	for (;;) {                              // Forever loop
		__asm__ volatile ("hlt");           // Keep CPU halted
	}
}

/* `exit` command: Power off virtual machine and close QEMU completely */
static void cmd_exit(void) {
	vga_write("Shutting down QEMU via ACPI...\n"); // Notify user
	outw(0x604, 0x2000);                    // Send ACPI shutdown signal to modern QEMU (port 0x604)
	outw(0xB004, 0x2000);                   // Fallback ACPI shutdown port for older QEMU / Bochs
	outw(0x4004, 0x3400);                   // Fallback ACPI shutdown port for VirtualBox

	vga_write("ACPI power-off not supported on this machine. Halting CPU.\n"); // Fallback on real PC
	__asm__ volatile ("cli");               // Disable interrupts
	for (;;) {                              // Infinite halt loop
		__asm__ volatile ("hlt");           // Stop CPU
	}
}

/* Match the user's command line string against built-in commands and run it */
static void shell_execute(const char* input) {
	const char* cmd = skip_spaces(input);   // Ignore any leading spaces
	if (*cmd == '\0') {                     // If user just pressed Enter on an empty line
		return;                             // Do nothing and show next prompt
	}

	if (strcmp(cmd, "help") == 0) {         // Check for `help`
		cmd_help();                         // Print command list
	} else if (strcmp(cmd, "clear") == 0) { // Check for `clear`
		vga_clear();                        // Clear screen
	} else if (strcmp(cmd, "about") == 0) { // Check for `about`
		cmd_about();                        // Print OS info
	} else if (strcmp(cmd, "uptime") == 0) { // Check for `uptime`
		cmd_uptime();                       // Print PIT uptime
	} else if (strcmp(cmd, "sysinfo") == 0) { // Check for `sysinfo`
		cmd_sysinfo();                      // Print system/memory info
	} else if (strcmp(cmd, "echo") == 0) {  // Check for `echo` with no text
		vga_putchar('\n');                  // Print blank line
	} else if (strncmp(cmd, "echo ", 5) == 0) { // Check for `echo <text>`
		vga_write(cmd + 5);                 // Print everything after "echo "
		vga_putchar('\n');                  // End with newline
	} else if (strcmp(cmd, "color") == 0) { // Check for `color` with no arguments
		cmd_color("");                      // Print usage help
	} else if (strncmp(cmd, "color ", 6) == 0) { // Check for `color <args>`
		cmd_color(cmd + 6);                 // Parse and apply colors
	} else if (strcmp(cmd, "panic") == 0) { // Check for `panic`
		__asm__ volatile ("int $0");        // Trigger software interrupt 0 (Division By Zero test)
	} else if (strcmp(cmd, "reboot") == 0) { // Check for `reboot`
		cmd_reboot();                       // Reboot machine
	} else if (strcmp(cmd, "halt") == 0) {  // Check for `halt`
		cmd_halt();                         // Halt CPU
	} else if (strcmp(cmd, "exit") == 0) {  // Check for `exit`
		cmd_exit();                         // Power off QEMU
	} else {                                // No built-in command matched
		vga_write("Unknown command: '");    // Print error prefix
		vga_write(cmd);                     // Echo unrecognized command
		vga_write("'. Type 'help' for available commands.\n"); // Suggest `help`
	}
}

/* Process one character received from the keyboard ring buffer */
static void shell_handle_char(char c) {
	if (c == '\x0C') {                      // Check for Ctrl+L (Form Feed 0x0C)
		vga_clear();                        // Clear screen
		shell_print_prompt();               // Redraw "TestOS> " prompt
		for (size_t i = 0; i < cmd_len; i++) { // Redraw any text the user already typed
			vga_putchar(cmd_buffer[i]);     // Print saved character
		}
		return;                             // Done handling Ctrl+L
	}

	if (c == '\n') {                        // Check for Enter key
		vga_putchar('\n');                  // Move cursor to next line
		cmd_buffer[cmd_len] = '\0';         // Null-terminate the command string
		shell_execute(cmd_buffer);          // Parse and execute the command
		cmd_len = 0;                        // Reset command buffer length for next line
		shell_print_prompt();               // Display fresh "TestOS> " prompt
		return;                             // Done handling Enter
	}

	if (c == '\b') {                        // Check for Backspace key
		if (cmd_len > 0) {                  // Only delete if user actually typed something (protects prompt!)
			cmd_len--;                      // Remove last char from command buffer
			vga_putchar('\b');              // Erase last char on VGA screen
		}
		return;                             // Done handling Backspace
	}

	if (c >= ' ' && c <= '~') {             // Check if character is printable ASCII (space..tilde)
		if (cmd_len < SHELL_BUFFER_SIZE - 1) { // Leave 1 byte room for null terminator '\0'
			cmd_buffer[cmd_len++] = c;      // Save character into command buffer
			vga_putchar(c);                 // Echo character onto screen
		}
	}
}

/* Initialize shell buffer state and print initial prompt */
void shell_init(void) {
	memset(cmd_buffer, 0, sizeof(cmd_buffer)); // Zero out entire command buffer
	cmd_len = 0;                               // Reset typed length to 0
	vga_log_info("Interactive Shell ready. Type 'help' to list commands."); // Show hint
	vga_putchar('\n');                         // Blank line before prompt
	shell_print_prompt();                      // Print "TestOS> "
}

/* Main shell event loop: processes keystrokes and sleeps cleanly with `hlt` when idle */
void shell_run(void) {
	for (;;) {                              // Run forever
		__asm__ volatile ("cli");           // Briefly disable interrupts to check buffer safely
		if (keyboard_has_char()) {          // Did IRQ 1 put a character into the ring buffer?
			char c = keyboard_getchar();    // Pop oldest character from ring buffer
			__asm__ volatile ("sti");       // Re-enable interrupts before handling character
			shell_handle_char(c);           // Process character (echo or execute command)
		} else {                            // Ring buffer is empty
			__asm__ volatile ("sti; hlt");  // Atomically enable interrupts and sleep until next IRQ
		}
	}
}
