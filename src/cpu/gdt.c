#include "cpu/gdt.h"

/*
 * 5-entry flat-memory-model GDT:
 *   0x00 (Index 0): Null descriptor (Required by x86 CPU)
 *   0x08 (Index 1): Kernel Code Segment (Ring 0, Execute/Read)
 *   0x10 (Index 2): Kernel Data Segment (Ring 0, Read/Write)
 *   0x18 (Index 3): User Code Segment   (Ring 3, Execute/Read)
 *   0x20 (Index 4): User Data Segment   (Ring 3, Read/Write)
 */
static struct gdt_entry gdt_entries[5];
static struct gdt_ptr   gdt_pointer;

extern void gdt_flush(uint32_t gdt_ptr_addr);

static void gdt_set_gate(int index, uint32_t base, uint32_t limit, uint8_t access, uint8_t gran) {
	gdt_entries[index].base_low    = (uint16_t)(base & 0xFFFF);
	gdt_entries[index].base_middle = (uint8_t)((base >> 16) & 0xFF);
	gdt_entries[index].base_high   = (uint8_t)((base >> 24) & 0xFF);

	gdt_entries[index].limit_low   = (uint16_t)(limit & 0xFFFF);
	gdt_entries[index].granularity = (uint8_t)((limit >> 16) & 0x0F);

	gdt_entries[index].granularity |= (gran & 0xF0);
	gdt_entries[index].access       = access;
}

void gdt_init(void) {
	gdt_pointer.limit = (uint16_t)(sizeof(struct gdt_entry) * 5 - 1);
	gdt_pointer.base  = (uint32_t)&gdt_entries;

	gdt_set_gate(0, 0, 0, 0, 0);
	gdt_set_gate(1, 0, 0xFFFFFFFF, 0x9A, 0xCF);
	gdt_set_gate(2, 0, 0xFFFFFFFF, 0x92, 0xCF);
	gdt_set_gate(3, 0, 0xFFFFFFFF, 0xFA, 0xCF);
	gdt_set_gate(4, 0, 0xFFFFFFFF, 0xF2, 0xCF);

	gdt_flush((uint32_t)&gdt_pointer);
}
