#include "cpu/idt.h"
#include "cpu/pic.h"
#include "drivers/vga.h"

static struct idt_entry idt_entries[IDT_ENTRIES];
static struct idt_ptr   idt_pointer;
static irq_handler_t    irq_handlers[16];

extern void idt_load(uint32_t idt_ptr_addr);

/* Assembly ISR stubs (CPU Exceptions 0..31) */
extern void isr0(void);  extern void isr1(void);  extern void isr2(void);  extern void isr3(void);
extern void isr4(void);  extern void isr5(void);  extern void isr6(void);  extern void isr7(void);
extern void isr8(void);  extern void isr9(void);  extern void isr10(void); extern void isr11(void);
extern void isr12(void); extern void isr13(void); extern void isr14(void); extern void isr15(void);
extern void isr16(void); extern void isr17(void); extern void isr18(void); extern void isr19(void);
extern void isr20(void); extern void isr21(void); extern void isr22(void); extern void isr23(void);
extern void isr24(void); extern void isr25(void); extern void isr26(void); extern void isr27(void);
extern void isr28(void); extern void isr29(void); extern void isr30(void); extern void isr31(void);

/* Assembly IRQ stubs (Hardware Interrupts 0..15 -> Vectors 32..47) */
extern void irq0(void);  extern void irq1(void);  extern void irq2(void);  extern void irq3(void);
extern void irq4(void);  extern void irq5(void);  extern void irq6(void);  extern void irq7(void);
extern void irq8(void);  extern void irq9(void);  extern void irq10(void); extern void irq11(void);
extern void irq12(void); extern void irq13(void); extern void irq14(void); extern void irq15(void);

static const char* exception_messages[32] = {
	"Division By Zero",
	"Debug Exception",
	"Non-Maskable Interrupt",
	"Breakpoint",
	"Into Detected Overflow",
	"Out of Bounds",
	"Invalid Opcode",
	"No Coprocessor",
	"Double Fault",
	"Coprocessor Segment Overrun",
	"Bad TSS",
	"Segment Not Present",
	"Stack Fault",
	"General Protection Fault",
	"Page Fault",
	"Unknown Interrupt",
	"Coprocessor Fault",
	"Alignment Check",
	"Machine Check",
	"SIMD Floating-Point Exception",
	"Virtualization Exception",
	"Control Protection Exception",
	"Reserved",
	"Reserved",
	"Reserved",
	"Reserved",
	"Reserved",
	"Reserved",
	"Reserved",
	"Reserved",
	"Security Exception",
	"Reserved"
};

static void idt_set_gate(uint8_t num, uint32_t base, uint16_t selector, uint8_t flags) {
	idt_entries[num].base_low  = (uint16_t)(base & 0xFFFF);
	idt_entries[num].base_high = (uint16_t)((base >> 16) & 0xFFFF);
	idt_entries[num].selector  = selector;
	idt_entries[num].always0   = 0;
	idt_entries[num].flags     = flags;
}

void idt_init(void) {
	idt_pointer.limit = (uint16_t)(sizeof(struct idt_entry) * IDT_ENTRIES - 1);
	idt_pointer.base  = (uint32_t)&idt_entries;

	for (int i = 0; i < IDT_ENTRIES; i++) {
		idt_set_gate((uint8_t)i, 0, 0, 0);
	}
	for (int i = 0; i < 16; i++) {
		irq_handlers[i] = NULL;
	}

	/* Install CPU Exception Gates (0x8E = Present, Ring 0, 32-bit Interrupt Gate) */
	idt_set_gate(0,  (uint32_t)isr0,  0x08, 0x8E);
	idt_set_gate(1,  (uint32_t)isr1,  0x08, 0x8E);
	idt_set_gate(2,  (uint32_t)isr2,  0x08, 0x8E);
	idt_set_gate(3,  (uint32_t)isr3,  0x08, 0x8E);
	idt_set_gate(4,  (uint32_t)isr4,  0x08, 0x8E);
	idt_set_gate(5,  (uint32_t)isr5,  0x08, 0x8E);
	idt_set_gate(6,  (uint32_t)isr6,  0x08, 0x8E);
	idt_set_gate(7,  (uint32_t)isr7,  0x08, 0x8E);
	idt_set_gate(8,  (uint32_t)isr8,  0x08, 0x8E);
	idt_set_gate(9,  (uint32_t)isr9,  0x08, 0x8E);
	idt_set_gate(10, (uint32_t)isr10, 0x08, 0x8E);
	idt_set_gate(11, (uint32_t)isr11, 0x08, 0x8E);
	idt_set_gate(12, (uint32_t)isr12, 0x08, 0x8E);
	idt_set_gate(13, (uint32_t)isr13, 0x08, 0x8E);
	idt_set_gate(14, (uint32_t)isr14, 0x08, 0x8E);
	idt_set_gate(15, (uint32_t)isr15, 0x08, 0x8E);
	idt_set_gate(16, (uint32_t)isr16, 0x08, 0x8E);
	idt_set_gate(17, (uint32_t)isr17, 0x08, 0x8E);
	idt_set_gate(18, (uint32_t)isr18, 0x08, 0x8E);
	idt_set_gate(19, (uint32_t)isr19, 0x08, 0x8E);
	idt_set_gate(20, (uint32_t)isr20, 0x08, 0x8E);
	idt_set_gate(21, (uint32_t)isr21, 0x08, 0x8E);
	idt_set_gate(22, (uint32_t)isr22, 0x08, 0x8E);
	idt_set_gate(23, (uint32_t)isr23, 0x08, 0x8E);
	idt_set_gate(24, (uint32_t)isr24, 0x08, 0x8E);
	idt_set_gate(25, (uint32_t)isr25, 0x08, 0x8E);
	idt_set_gate(26, (uint32_t)isr26, 0x08, 0x8E);
	idt_set_gate(27, (uint32_t)isr27, 0x08, 0x8E);
	idt_set_gate(28, (uint32_t)isr28, 0x08, 0x8E);
	idt_set_gate(29, (uint32_t)isr29, 0x08, 0x8E);
	idt_set_gate(30, (uint32_t)isr30, 0x08, 0x8E);
	idt_set_gate(31, (uint32_t)isr31, 0x08, 0x8E);

	/* Install Hardware IRQ Gates (Vectors 32..47) */
	idt_set_gate(32, (uint32_t)irq0,  0x08, 0x8E);
	idt_set_gate(33, (uint32_t)irq1,  0x08, 0x8E);
	idt_set_gate(34, (uint32_t)irq2,  0x08, 0x8E);
	idt_set_gate(35, (uint32_t)irq3,  0x08, 0x8E);
	idt_set_gate(36, (uint32_t)irq4,  0x08, 0x8E);
	idt_set_gate(37, (uint32_t)irq5,  0x08, 0x8E);
	idt_set_gate(38, (uint32_t)irq6,  0x08, 0x8E);
	idt_set_gate(39, (uint32_t)irq7,  0x08, 0x8E);
	idt_set_gate(40, (uint32_t)irq8,  0x08, 0x8E);
	idt_set_gate(41, (uint32_t)irq9,  0x08, 0x8E);
	idt_set_gate(42, (uint32_t)irq10, 0x08, 0x8E);
	idt_set_gate(43, (uint32_t)irq11, 0x08, 0x8E);
	idt_set_gate(44, (uint32_t)irq12, 0x08, 0x8E);
	idt_set_gate(45, (uint32_t)irq13, 0x08, 0x8E);
	idt_set_gate(46, (uint32_t)irq14, 0x08, 0x8E);
	idt_set_gate(47, (uint32_t)irq15, 0x08, 0x8E);

	idt_load((uint32_t)&idt_pointer);
}

void idt_register_irq_handler(uint8_t irq, irq_handler_t handler) {
	if (irq < 16) {
		irq_handlers[irq] = handler;
	}
}

void isr_handler(registers_t* regs) {
	vga_set_color(VGA_COLOR_WHITE, VGA_COLOR_RED);
	vga_clear();

	vga_write("================================================================================");
	vga_write("                        KERNEL PANIC: CPU EXCEPTION                             ");
	vga_write("================================================================================\n");

	vga_write(" Exception #");
	vga_write_dec((int)regs->int_no);
	vga_write(": ");
	if (regs->int_no < 32) {
		vga_write(exception_messages[regs->int_no]);
	} else {
		vga_write("Unknown Exception");
	}
	vga_write("\n Error Code: ");
	vga_write_hex(regs->err_code);
	vga_write("\n\n Register Dump:\n");

	vga_write("   EAX="); vga_write_hex(regs->eax);
	vga_write("  EBX="); vga_write_hex(regs->ebx);
	vga_write("  ECX="); vga_write_hex(regs->ecx);
	vga_write("  EDX="); vga_write_hex(regs->edx);
	vga_putchar('\n');

	vga_write("   ESI="); vga_write_hex(regs->esi);
	vga_write("  EDI="); vga_write_hex(regs->edi);
	vga_write("  EBP="); vga_write_hex(regs->ebp);
	vga_write("  ESP="); vga_write_hex(regs->esp);
	vga_putchar('\n');

	vga_write("   EIP="); vga_write_hex(regs->eip);
	vga_write("  CS ="); vga_write_hex(regs->cs);
	vga_write("  EFLAGS="); vga_write_hex(regs->eflags);
	vga_write("\n\n System Halted.");

	__asm__ volatile ("cli; hlt");
	for (;;) {
		__asm__ volatile ("hlt");
	}
}

void irq_handler(registers_t* regs) {
	uint8_t irq = (uint8_t)(regs->int_no - 32);

	if (irq < 16 && irq_handlers[irq] != NULL) {
		irq_handlers[irq](regs);
	}

	pic_send_eoi(irq);
}
