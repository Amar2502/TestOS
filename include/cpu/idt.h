#ifndef CPU_IDT_H               // Prevent multiple inclusion of idt.h
#define CPU_IDT_H               // Mark CPU_IDT_H as defined

#include "common/types.h"       // Include fixed-width integer types

#define IDT_ENTRIES 256         // x86 supports 256 interrupt vectors (0 through 255)

/* A single 8-byte Interrupt Descriptor Table entry pointing to an ISR/IRQ handler */
struct idt_entry {
	uint16_t base_low;          // Lower 16 bits of the handler function's memory address
	uint16_t selector;          // Code segment selector from GDT (0x08 = Kernel Code)
	uint8_t  always0;           // Unused byte required by x86 hardware to be 0
	uint8_t  flags;             // Gate type (interrupt gate), Ring privilege, and Present bit
	uint16_t base_high;         // Upper 16 bits of the handler function's memory address
} __attribute__((packed));      // Disable struct padding so hardware reads exact 8 bytes

/* 6-byte pointer structure given to the CPU's `lidt` instruction */
struct idt_ptr {
	uint16_t limit;             // Total byte size of the IDT table minus 1
	uint32_t base;              // Memory address where the IDT array starts
} __attribute__((packed));      // Disable struct padding to preserve exact 6-byte layout

/* Snapshot of all CPU registers saved on the stack when an interrupt occurs */
typedef struct {
	uint32_t ds;                                     // Saved Data Segment selector
	uint32_t edi, esi, ebp, esp, ebx, edx, ecx, eax; // General-purpose registers saved by `pusha`
	uint32_t int_no, err_code;                       // Interrupt vector number and error code
	uint32_t eip, cs, eflags, useresp, ss;           // Automatically pushed by CPU on interrupt
} registers_t;

typedef void (*irq_handler_t)(registers_t* regs);    // Function pointer type for device IRQ callbacks

void idt_init(void);                                 // Initialize all 256 IDT entries and load IDTR
void idt_register_irq_handler(uint8_t irq, irq_handler_t handler); // Attach a driver callback to IRQ 0..15

#endif                          // End of CPU_IDT_H header guard
