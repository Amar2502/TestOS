#include "kernel/shell.h"
#include "drivers/vga.h"
#include "drivers/timer.h"
#include "drivers/keyboard.h"
#include "common/string.h"
#include "common/io.h"
#include "common/types.h"

#define SHELL_BUFFER_SIZE 256

static char   cmd_buffer[SHELL_BUFFER_SIZE];
static size_t cmd_len = 0;

static void shell_print_prompt(void) {
	vga_write("TestOS> ");
}

static const char* skip_spaces(const char* str) {
	while (*str == ' ' || *str == '\t') {
		str++;
	}
	return str;
}

static int parse_color_name(const char* name, enum vga_color* out_color) {
	if (strcmp(name, "black") == 0)   { *out_color = VGA_COLOR_BLACK; return 1; }
	if (strcmp(name, "blue") == 0)    { *out_color = VGA_COLOR_BLUE; return 1; }
	if (strcmp(name, "green") == 0)   { *out_color = VGA_COLOR_GREEN; return 1; }
	if (strcmp(name, "cyan") == 0)    { *out_color = VGA_COLOR_CYAN; return 1; }
	if (strcmp(name, "red") == 0)     { *out_color = VGA_COLOR_RED; return 1; }
	if (strcmp(name, "magenta") == 0) { *out_color = VGA_COLOR_MAGENTA; return 1; }
	if (strcmp(name, "brown") == 0)   { *out_color = VGA_COLOR_BROWN; return 1; }
	if (strcmp(name, "grey") == 0)    { *out_color = VGA_COLOR_LIGHT_GREY; return 1; }
	if (strcmp(name, "yellow") == 0)  { *out_color = VGA_COLOR_YELLOW; return 1; }
	if (strcmp(name, "white") == 0)   { *out_color = VGA_COLOR_WHITE; return 1; }
	return 0;
}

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

static void cmd_about(void) {
	vga_write("TestOS Miniature Kernel (v0.3 - Phase 3 Interactive Shell)\n");
	vga_write("Architecture : 32-bit x86 Protected Mode (Freestanding C + NASM)\n");
	vga_write("Subsystems   : Multiboot, GDT, IDT, 8259 PIC, 100Hz PIT, PS/2 KBD, VGA\n");
}

static void cmd_uptime(void) {
	uint32_t seconds = timer_get_seconds();
	uint32_t ticks   = timer_get_ticks();

	vga_write("System Uptime : ");
	vga_write_dec((int)seconds);
	vga_write(" seconds (");
	vga_write_dec((int)ticks);
	vga_write(" ticks @ 100 Hz)\n");
}

static void cmd_sysinfo(void) {
	vga_write("TestOS Hardware & Memory Status:\n");
	vga_write("  Kernel Load Address : ");
	vga_write_hex(0x00100000);
	vga_write(" (1 MB Extended Memory)\n");

	vga_write("  VGA Video Buffer    : ");
	vga_write_hex(0x000B8000);
	vga_write(" (");
	vga_write_dec(VGA_WIDTH);
	vga_write("x");
	vga_write_dec(VGA_HEIGHT);
	vga_write(" Text Mode)\n");

	vga_write("  Privilege Level     : Ring 0 (Kernel Mode)\n");
	vga_write("  Interrupts          : Enabled (IDT 256 vectors, PIC remapped 32-47)\n");
}

static void cmd_color(const char* args) {
	args = skip_spaces(args);
	if (*args == '\0') {
		vga_write("Usage: color <fg> [bg]\n");
		vga_write("Colors: black, blue, green, cyan, red, magenta, brown, grey, yellow, white\n");
		return;
	}

	char fg_buf[16];
	char bg_buf[16];
	size_t i = 0;

	while (*args != '\0' && *args != ' ' && i < sizeof(fg_buf) - 1) {
		fg_buf[i++] = *args++;
	}
	fg_buf[i] = '\0';

	enum vga_color fg = VGA_COLOR_WHITE;
	enum vga_color bg = VGA_COLOR_BLACK;

	if (!parse_color_name(fg_buf, &fg)) {
		vga_write("Unknown foreground color: ");
		vga_write(fg_buf);
		vga_putchar('\n');
		return;
	}

	args = skip_spaces(args);
	if (*args != '\0') {
		i = 0;
		while (*args != '\0' && *args != ' ' && i < sizeof(bg_buf) - 1) {
			bg_buf[i++] = *args++;
		}
		bg_buf[i] = '\0';

		if (!parse_color_name(bg_buf, &bg)) {
			vga_write("Unknown background color: ");
			vga_write(bg_buf);
			vga_putchar('\n');
			return;
		}
	}

	vga_set_color(fg, bg);
	vga_write("Terminal color updated.\n");
}

static void cmd_reboot(void) {
	vga_write("Rebooting system...\n");
	/* Pulse CPU Reset line via 8042 PS/2 Keyboard Controller (port 0x64) */
	uint8_t good = 0x02;
	while (good & 0x02) {
		good = inb(0x64);
	}
	outb(0x64, 0xFE);

	/* Fallback halt if emulator does not reset immediately */
	for (;;) {
		__asm__ volatile ("hlt");
	}
}

static void cmd_halt(void) {
	vga_write("Halting CPU. It is now safe to close QEMU.\n");
	__asm__ volatile ("cli");
	for (;;) {
		__asm__ volatile ("hlt");
	}
}

static void cmd_exit(void) {
	vga_write("Shutting down QEMU via ACPI...\n");
	/* QEMU / Bochs / VirtualBox ACPI power-off ports */
	outw(0x604, 0x2000);  /* Modern QEMU (i440fx / PIIX4) */
	outw(0xB004, 0x2000); /* Legacy QEMU / Bochs */
	outw(0x4004, 0x3400); /* VirtualBox */

	/* Fallback halt if running on physical hardware without full ACPI AML */
	vga_write("ACPI power-off not supported on this machine. Halting CPU.\n");
	__asm__ volatile ("cli");
	for (;;) {
		__asm__ volatile ("hlt");
	}
}

static void shell_execute(const char* input) {
	const char* cmd = skip_spaces(input);
	if (*cmd == '\0') {
		return;
	}

	if (strcmp(cmd, "help") == 0) {
		cmd_help();
	} else if (strcmp(cmd, "clear") == 0) {
		vga_clear();
	} else if (strcmp(cmd, "about") == 0) {
		cmd_about();
	} else if (strcmp(cmd, "uptime") == 0) {
		cmd_uptime();
	} else if (strcmp(cmd, "sysinfo") == 0) {
		cmd_sysinfo();
	} else if (strcmp(cmd, "echo") == 0) {
		vga_putchar('\n');
	} else if (strncmp(cmd, "echo ", 5) == 0) {
		vga_write(cmd + 5);
		vga_putchar('\n');
	} else if (strcmp(cmd, "color") == 0) {
		cmd_color("");
	} else if (strncmp(cmd, "color ", 6) == 0) {
		cmd_color(cmd + 6);
	} else if (strcmp(cmd, "panic") == 0) {
		/* Intentionally trigger IDT Vector 0 (Division By Zero) for testing */
		__asm__ volatile ("int $0");
	} else if (strcmp(cmd, "reboot") == 0) {
		cmd_reboot();
	} else if (strcmp(cmd, "halt") == 0) {
		cmd_halt();
	} else if (strcmp(cmd, "exit") == 0) {
		cmd_exit();
	} else {
		vga_write("Unknown command: '");
		vga_write(cmd);
		vga_write("'. Type 'help' for available commands.\n");
	}
}

static void shell_handle_char(char c) {
	if (c == '\x0C') {
		/* Ctrl+L: Clear screen and preserve current line prompt */
		vga_clear();
		shell_print_prompt();
		for (size_t i = 0; i < cmd_len; i++) {
			vga_putchar(cmd_buffer[i]);
		}
		return;
	}

	if (c == '\n') {
		vga_putchar('\n');
		cmd_buffer[cmd_len] = '\0';
		shell_execute(cmd_buffer);
		cmd_len = 0;
		shell_print_prompt();
		return;
	}

	if (c == '\b') {
		if (cmd_len > 0) {
			cmd_len--;
			vga_putchar('\b');
		}
		return;
	}

	if (c >= ' ' && c <= '~') {
		if (cmd_len < SHELL_BUFFER_SIZE - 1) {
			cmd_buffer[cmd_len++] = c;
			vga_putchar(c);
		}
	}
}

void shell_init(void) {
	memset(cmd_buffer, 0, sizeof(cmd_buffer));
	cmd_len = 0;
	vga_log_info("Interactive Shell ready. Type 'help' to list commands.");
	vga_putchar('\n');
	shell_print_prompt();
}

void shell_run(void) {
	for (;;) {
		__asm__ volatile ("cli");
		if (keyboard_has_char()) {
			char c = keyboard_getchar();
			__asm__ volatile ("sti");
			shell_handle_char(c);
		} else {
			/* Atomically enable interrupts and sleep until next IRQ */
			__asm__ volatile ("sti; hlt");
		}
	}
}
