#ifndef CPU_GDT_H               // Prevent multiple inclusion of gdt.h
#define CPU_GDT_H               // Mark CPU_GDT_H as defined

#include "common/types.h"       // Include uint8_t, uint16_t, uint32_t

/* A single 8-byte Global Descriptor Table entry defining one memory segment */
struct gdt_entry {
	uint16_t limit_low;         // Lower 16 bits of the segment size limit
	uint16_t base_low;          // Lower 16 bits of the segment starting address
	uint8_t  base_middle;       // Middle 8 bits (bits 16..23) of the starting address
	uint8_t  access;            // Access byte: Present bit, Ring privilege (0/3), Code/Data type
	uint8_t  granularity;       // Flags (4KB page scaling, 32-bit mode) + upper 4 bits of limit
	uint8_t  base_high;         // Upper 8 bits (bits 24..31) of the starting address
} __attribute__((packed));      // Tell GCC not to insert padding bytes between struct fields

/* 6-byte pointer structure given to the CPU's `lgdt` instruction */
struct gdt_ptr {
	uint16_t limit;             // Total byte size of the GDT table minus 1
	uint32_t base;              // Memory address where the GDT array starts
} __attribute__((packed));      // Keep exact 6-byte layout with no compiler padding

void gdt_init(void);            // Build the 5 GDT entries and load them into the CPU

#endif                          // End of CPU_GDT_H header guard
