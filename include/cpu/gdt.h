#ifndef CPU_GDT_H
#define CPU_GDT_H

#include "common/types.h"

/*
 * A single 8-byte GDT Segment Descriptor.
 * Defines the base address, limit (size), access rights, and granularity
 * of a memory segment in 32-bit x86 Protected Mode.
 */
struct gdt_entry {
	uint16_t limit_low;    /* Bits 0..15 of segment limit */
	uint16_t base_low;     /* Bits 0..15 of base address */
	uint8_t  base_middle;  /* Bits 16..23 of base address */
	uint8_t  access;       /* Present, Ring (DPL), Type, Execute/Read flags */
	uint8_t  granularity;  /* Flags (4KB granularity, 32-bit mode) + Limit bits 16..19 */
	uint8_t  base_high;    /* Bits 24..31 of base address */
} __attribute__((packed));

/*
 * Pointer structure passed to the `lgdt` instruction.
 */
struct gdt_ptr {
	uint16_t limit;        /* Total size of GDT in bytes minus 1 */
	uint32_t base;         /* Linear address of the first GDT entry */
} __attribute__((packed));

void gdt_init(void);

#endif
