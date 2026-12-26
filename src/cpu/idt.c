#include "cpu/idt.h"                    // Include IDT structures, registers_t, and prototypes
#include "cpu/pic.h"                    // Include pic_send_eoi() to acknowledge hardware IRQs
#include "drivers/vga.h"                // Include VGA functions to print Kernel Panic messages

static struct idt_entry idt_entries[IDT_ENTRIES]; // Array of 256 IDT gate entries
static struct idt_ptr   idt_pointer;              // 6-byte pointer structure passed to `lidt`
static irq_handler_t    irq_handlers[16];         // Lookup table of C callbacks for IRQs 0..15

extern void idt_load(uint32_t idt_ptr_addr);      // Assembly helper (interrupts.asm) to load IDTR

/* Declare the 32 assembly CPU exception stubs (defined in interrupts.asm) */
extern void isr0(void);  extern void isr1(void);  extern void isr2(void);  extern void isr3(void);   // ISRs 0..3
extern void isr4(void);  extern void isr5(void);  extern void isr6(void);  extern void isr7(void);   // ISRs 4..7
extern void isr8(void);  extern void isr9(void);  extern void isr10(void); extern void isr11(void);  // ISRs 8..11
extern void isr12(void); extern void isr13(void); extern void isr14(void); extern void isr15(void);  // ISRs 12..15
extern void isr16(void); extern void isr17(void); extern void isr18(void); extern void isr19(void);  // ISRs 16..19
extern void isr20(void); extern void isr21(void); extern void isr22(void); extern void isr23(void);  // ISRs 20..23
extern void isr24(void); extern void isr25(void); extern void isr26(void); extern void isr27(void);  // ISRs 24..27
extern void isr28(void); extern void isr29(void); extern void isr30(void); extern void isr31(void);  // ISRs 28..31

/* Declare the 16 assembly hardware IRQ stubs (defined in interrupts.asm) */
extern void irq0(void);  extern void irq1(void);  extern void irq2(void);  extern void irq3(void);   // IRQs 0..3
extern void irq4(void);  extern void irq5(void);  extern void irq6(void);  extern void irq7(void);   // IRQs 4..7
extern void irq8(void);  extern void irq9(void);  extern void irq10(void); extern void irq11(void);  // IRQs 8..11
extern void irq12(void); extern void irq13(void); extern void irq14(void); extern void irq15(void);  // IRQs 12..15

/* Human-readable names for Intel's 32 CPU exception vectors (0..31) */
static const char* exception_messages[32] = {
	"Division By Zero",                 // Vector 0
	"Debug Exception",                  // Vector 1
	"Non-Maskable Interrupt",           // Vector 2
	"Breakpoint",                       // Vector 3
	"Into Detected Overflow",           // Vector 4
	"Out of Bounds",                    // Vector 5
	"Invalid Opcode",                   // Vector 6
	"No Coprocessor",                   // Vector 7
	"Double Fault",                     // Vector 8
	"Coprocessor Segment Overrun",      // Vector 9
	"Bad TSS",                          // Vector 10
	"Segment Not Present",              // Vector 11
	"Stack Fault",                      // Vector 12
	"General Protection Fault",         // Vector 13
	"Page Fault",                       // Vector 14
	"Unknown Interrupt",                // Vector 15
	"Coprocessor Fault",                // Vector 16
	"Alignment Check",                  // Vector 17
	"Machine Check",                    // Vector 18
	"SIMD Floating-Point Exception",    // Vector 19
	"Virtualization Exception",         // Vector 20
	"Control Protection Exception",     // Vector 21
	"Reserved",                         // Vector 22
	"Reserved",                         // Vector 23
	"Reserved",                         // Vector 24
	"Reserved",                         // Vector 25
	"Reserved",                         // Vector 26
	"Reserved",                         // Vector 27
	"Reserved",                         // Vector 28
	"Reserved",                         // Vector 29
	"Security Exception",               // Vector 30
	"Reserved"                          // Vector 31
};

/* Helper function to fill one 8-byte IDT entry */
static void idt_set_gate(uint8_t num, uint32_t base, uint16_t selector, uint8_t flags) {
	idt_entries[num].base_low  = (uint16_t)(base & 0xFFFF);         // Store lower 16 bits of handler address
	idt_entries[num].base_high = (uint16_t)((base >> 16) & 0xFFFF); // Store upper 16 bits of handler address
	idt_entries[num].selector  = selector;                          // Store GDT code selector (0x08)
	idt_entries[num].always0   = 0;                                 // Reserved byte must be 0
	idt_entries[num].flags     = flags;                             // Set gate type, privilege, and present bit
}

/* Populate the IDT with ISRs (0..31) and IRQs (32..47), then load it into the CPU */
void idt_init(void) {
	idt_pointer.limit = (uint16_t)(sizeof(struct idt_entry) * IDT_ENTRIES - 1); // Byte size of 256 entries minus 1
	idt_pointer.base  = (uint32_t)&idt_entries;                                 // Starting address of IDT array

	for (int i = 0; i < IDT_ENTRIES; i++) { // Loop over all 256 IDT slots
		idt_set_gate((uint8_t)i, 0, 0, 0);  // Clear each slot to 0 (not present) initially
	}
	for (int i = 0; i < 16; i++) {          // Loop over all 16 hardware IRQ slots
		irq_handlers[i] = NULL;             // Start with no device drivers registered
	}

	/* Install CPU Exception Gates (0x8E = Present, Ring 0, 32-bit Interrupt Gate) */
	idt_set_gate(0,  (uint32_t)isr0,  0x08, 0x8E); // Vector 0:  Division By Zero
	idt_set_gate(1,  (uint32_t)isr1,  0x08, 0x8E); // Vector 1:  Debug
	idt_set_gate(2,  (uint32_t)isr2,  0x08, 0x8E); // Vector 2:  Non-Maskable Interrupt
	idt_set_gate(3,  (uint32_t)isr3,  0x08, 0x8E); // Vector 3:  Breakpoint
	idt_set_gate(4,  (uint32_t)isr4,  0x08, 0x8E); // Vector 4:  Overflow
	idt_set_gate(5,  (uint32_t)isr5,  0x08, 0x8E); // Vector 5:  Out of Bounds
	idt_set_gate(6,  (uint32_t)isr6,  0x08, 0x8E); // Vector 6:  Invalid Opcode
	idt_set_gate(7,  (uint32_t)isr7,  0x08, 0x8E); // Vector 7:  No Coprocessor
	idt_set_gate(8,  (uint32_t)isr8,  0x08, 0x8E); // Vector 8:  Double Fault
	idt_set_gate(9,  (uint32_t)isr9,  0x08, 0x8E); // Vector 9:  Coprocessor Segment Overrun
	idt_set_gate(10, (uint32_t)isr10, 0x08, 0x8E); // Vector 10: Invalid TSS
	idt_set_gate(11, (uint32_t)isr11, 0x08, 0x8E); // Vector 11: Segment Not Present
	idt_set_gate(12, (uint32_t)isr12, 0x08, 0x8E); // Vector 12: Stack Fault
	idt_set_gate(13, (uint32_t)isr13, 0x08, 0x8E); // Vector 13: General Protection Fault
	idt_set_gate(14, (uint32_t)isr14, 0x08, 0x8E); // Vector 14: Page Fault
	idt_set_gate(15, (uint32_t)isr15, 0x08, 0x8E); // Vector 15: Unknown Interrupt
	idt_set_gate(16, (uint32_t)isr16, 0x08, 0x8E); // Vector 16: Coprocessor Fault
	idt_set_gate(17, (uint32_t)isr17, 0x08, 0x8E); // Vector 17: Alignment Check
	idt_set_gate(18, (uint32_t)isr18, 0x08, 0x8E); // Vector 18: Machine Check
	idt_set_gate(19, (uint32_t)isr19, 0x08, 0x8E); // Vector 19: SIMD Floating-Point Exception
	idt_set_gate(20, (uint32_t)isr20, 0x08, 0x8E); // Vector 20: Virtualization Exception
	idt_set_gate(21, (uint32_t)isr21, 0x08, 0x8E); // Vector 21: Control Protection Exception
	idt_set_gate(22, (uint32_t)isr22, 0x08, 0x8E); // Vector 22: Reserved
	idt_set_gate(23, (uint32_t)isr23, 0x08, 0x8E); // Vector 23: Reserved
	idt_set_gate(24, (uint32_t)isr24, 0x08, 0x8E); // Vector 24: Reserved
	idt_set_gate(25, (uint32_t)isr25, 0x08, 0x8E); // Vector 25: Reserved
	idt_set_gate(26, (uint32_t)isr26, 0x08, 0x8E); // Vector 26: Reserved
	idt_set_gate(27, (uint32_t)isr27, 0x08, 0x8E); // Vector 27: Reserved
	idt_set_gate(28, (uint32_t)isr28, 0x08, 0x8E); // Vector 28: Reserved
	idt_set_gate(29, (uint32_t)isr29, 0x08, 0x8E); // Vector 29: Reserved
	idt_set_gate(30, (uint32_t)isr30, 0x08, 0x8E); // Vector 30: Security Exception
	idt_set_gate(31, (uint32_t)isr31, 0x08, 0x8E); // Vector 31: Reserved

	/* Install Hardware IRQ Gates (Remapped by PIC to Vectors 32..47) */
	idt_set_gate(32, (uint32_t)irq0,  0x08, 0x8E); // Vector 32 (IRQ 0):  PIT System Timer
	idt_set_gate(33, (uint32_t)irq1,  0x08, 0x8E); // Vector 33 (IRQ 1):  PS/2 Keyboard
	idt_set_gate(34, (uint32_t)irq2,  0x08, 0x8E); // Vector 34 (IRQ 2):  PIC Cascade
	idt_set_gate(35, (uint32_t)irq3,  0x08, 0x8E); // Vector 35 (IRQ 3):  COM2
	idt_set_gate(36, (uint32_t)irq4,  0x08, 0x8E); // Vector 36 (IRQ 4):  COM1
	idt_set_gate(37, (uint32_t)irq5,  0x08, 0x8E); // Vector 37 (IRQ 5):  LPT2
	idt_set_gate(38, (uint32_t)irq6,  0x08, 0x8E); // Vector 38 (IRQ 6):  Floppy Disk
	idt_set_gate(39, (uint32_t)irq7,  0x08, 0x8E); // Vector 39 (IRQ 7):  LPT1
	idt_set_gate(40, (uint32_t)irq8,  0x08, 0x8E); // Vector 40 (IRQ 8):  RTC Clock
	idt_set_gate(41, (uint32_t)irq9,  0x08, 0x8E); // Vector 41 (IRQ 9):  Free / NIC
	idt_set_gate(42, (uint32_t)irq10, 0x08, 0x8E); // Vector 42 (IRQ 10): Free / NIC
	idt_set_gate(43, (uint32_t)irq11, 0x08, 0x8E); // Vector 43 (IRQ 11): Free / NIC
	idt_set_gate(44, (uint32_t)irq12, 0x08, 0x8E); // Vector 44 (IRQ 12): PS/2 Mouse
	idt_set_gate(45, (uint32_t)irq13, 0x08, 0x8E); // Vector 45 (IRQ 13): FPU
	idt_set_gate(46, (uint32_t)irq14, 0x08, 0x8E); // Vector 46 (IRQ 14): Primary ATA
	idt_set_gate(47, (uint32_t)irq15, 0x08, 0x8E); // Vector 47 (IRQ 15): Secondary ATA

	idt_load((uint32_t)&idt_pointer);              // Load IDT address and size into CPU's IDTR
}

/* Register a C driver callback function to handle a specific hardware IRQ (0..15) */
void idt_register_irq_handler(uint8_t irq, irq_handler_t handler) {
	if (irq < 16) {                             // Ensure IRQ index is valid (0..15)
		irq_handlers[irq] = handler;            // Save driver callback in the table
	}
}

/* Central C handler called from `isr_common_stub` when any CPU exception occurs */
void isr_handler(registers_t* regs) {
	vga_set_color(VGA_COLOR_WHITE, VGA_COLOR_RED); // Switch terminal to white text on red background
	vga_clear();                                   // Clear screen to show a clean Kernel Panic screen

	vga_write("================================================================================"); // Top divider line
	vga_write("                        KERNEL PANIC: CPU EXCEPTION                             "); // Panic title
	vga_write("================================================================================\n"); // Bottom divider

	vga_write(" Exception #");                     // Print exception label
	vga_write_dec((int)regs->int_no);               // Print exception number (0..31)
	vga_write(": ");                                // Separator before exception name
	if (regs->int_no < 32) {                        // Check if vector is a known CPU exception
		vga_write(exception_messages[regs->int_no]); // Print descriptive exception name
	} else {
		vga_write("Unknown Exception");             // Fallback label if vector >= 32
	}
	vga_write("\n Error Code: ");                   // Print error code label
	vga_write_hex(regs->err_code);                  // Print CPU error code in hex
	vga_write("\n\n Register Dump:\n");             // Section heading for CPU register snapshot

	vga_write("   EAX="); vga_write_hex(regs->eax); // Print EAX register value
	vga_write("  EBX="); vga_write_hex(regs->ebx);  // Print EBX register value
	vga_write("  ECX="); vga_write_hex(regs->ecx);  // Print ECX register value
	vga_write("  EDX="); vga_write_hex(regs->edx);  // Print EDX register value
	vga_putchar('\n');                              // Move to next line

	vga_write("   ESI="); vga_write_hex(regs->esi); // Print ESI register value
	vga_write("  EDI="); vga_write_hex(regs->edi);  // Print EDI register value
	vga_write("  EBP="); vga_write_hex(regs->ebp);  // Print EBP (base pointer) value
	vga_write("  ESP="); vga_write_hex(regs->esp);  // Print ESP (stack pointer) value
	vga_putchar('\n');                              // Move to next line

	vga_write("   EIP="); vga_write_hex(regs->eip); // Print EIP (instruction address where crash occurred)
	vga_write("  CS ="); vga_write_hex(regs->cs);   // Print CS (code segment) value
	vga_write("  EFLAGS="); vga_write_hex(regs->eflags); // Print CPU status flags
	vga_write("\n\n System Halted.");               // Tell user the system is frozen safely

	__asm__ volatile ("cli; hlt");                  // Disable interrupts and halt CPU
	for (;;) {                                      // Infinite safety loop
		__asm__ volatile ("hlt");                   // Keep CPU halted even if an NMI wakes it
	}
}

/* Central C dispatcher called from `irq_common_stub` when any hardware IRQ fires */
void irq_handler(registers_t* regs) {
	uint8_t irq = (uint8_t)(regs->int_no - 32);     // Convert IDT vector (32..47) back to IRQ# (0..15)

	if (irq < 16 && irq_handlers[irq] != NULL) {    // If a driver registered a callback for this IRQ
		irq_handlers[irq](regs);                    // Call the device driver's callback function
	}

	pic_send_eoi(irq);                              // Send End-of-Interrupt so PIC can send future IRQs
}
