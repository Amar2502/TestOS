#ifndef CPU_IDT_H
#define CPU_IDT_H

#include "common/types.h"

#define IDT_ENTRIES 256

/*
 * A single 8-byte Interrupt Descriptor Table entry (Interrupt Gate).
 */
struct idt_entry {
	uint16_t base_low;     /* Lower 16 bits of ISR handler address */
	uint16_t selector;     /* Kernel Code Segment selector (0x08) */
	uint8_t  always0;      /* Reserved byte, must be zero */
	uint8_t  flags;        /* Gate type, Privilege level (DPL), Present bit */
	uint16_t base_high;    /* Upper 16 bits of ISR handler address */
} __attribute__((packed));

/*
 * Pointer structure passed to the `lidt` instruction.
 */
struct idt_ptr {
	uint16_t limit;        /* Total size of IDT in bytes minus 1 */
	uint32_t base;         /* Linear address of the first IDT entry */
} __attribute__((packed));

/*
 * CPU register state snapshot pushed onto the stack when an interrupt fires.
 */
typedef struct {
	uint32_t ds;                                     /* Saved Data Segment */
	uint32_t edi, esi, ebp, esp, ebx, edx, ecx, eax; /* Pushed by pusha */
	uint32_t int_no, err_code;                       /* Interrupt vector & error code */
	uint32_t eip, cs, eflags, useresp, ss;           /* Pushed automatically by CPU */
} registers_t;

typedef void (*irq_handler_t)(registers_t* regs);

void idt_init(void);
void idt_register_irq_handler(uint8_t irq, irq_handler_t handler);

#endif
