#include "cpu/gdt.h"                    // Include GDT structures and function prototype

static struct gdt_entry gdt_entries[5]; // Array holding our 5 GDT segment descriptors
static struct gdt_ptr   gdt_pointer;    // 6-byte pointer structure passed to `lgdt`

extern void gdt_flush(uint32_t gdt_ptr_addr); // Assembly helper (interrupts.asm) to load GDTR

/* Helper function to encode base, limit, access, and flags into one 8-byte GDT entry */
static void gdt_set_gate(int index, uint32_t base, uint32_t limit, uint8_t access, uint8_t gran) {
	gdt_entries[index].base_low    = (uint16_t)(base & 0xFFFF);         // Store bits 0..15 of base address
	gdt_entries[index].base_middle = (uint8_t)((base >> 16) & 0xFF);    // Store bits 16..23 of base address
	gdt_entries[index].base_high   = (uint8_t)((base >> 24) & 0xFF);    // Store bits 24..31 of base address

	gdt_entries[index].limit_low   = (uint16_t)(limit & 0xFFFF);        // Store bits 0..15 of segment limit
	gdt_entries[index].granularity = (uint8_t)((limit >> 16) & 0x0F);   // Store bits 16..19 of limit in low nibble

	gdt_entries[index].granularity |= (gran & 0xF0);                    // Combine upper 4 flag bits (4KB scale, 32-bit)
	gdt_entries[index].access       = access;                           // Store segment access & privilege byte
}

/* Initialize the 5-entry flat-memory GDT and activate it on the CPU */
void gdt_init(void) {
	gdt_pointer.limit = (uint16_t)(sizeof(struct gdt_entry) * 5 - 1);   // Size of 5 entries (40 bytes) minus 1 = 39
	gdt_pointer.base  = (uint32_t)&gdt_entries;                         // Starting memory address of GDT array

	gdt_set_gate(0, 0, 0, 0, 0);                // Entry 0 (0x00): Mandatory Null descriptor
	gdt_set_gate(1, 0, 0xFFFFFFFF, 0x9A, 0xCF); // Entry 1 (0x08): Kernel Code (4GB, Ring 0, Exec/Read)
	gdt_set_gate(2, 0, 0xFFFFFFFF, 0x92, 0xCF); // Entry 2 (0x10): Kernel Data (4GB, Ring 0, Read/Write)
	gdt_set_gate(3, 0, 0xFFFFFFFF, 0xFA, 0xCF); // Entry 3 (0x18): User Code   (4GB, Ring 3, Exec/Read)
	gdt_set_gate(4, 0, 0xFFFFFFFF, 0xF2, 0xCF); // Entry 4 (0x20): User Data   (4GB, Ring 3, Read/Write)

	gdt_flush((uint32_t)&gdt_pointer);          // Load GDT into CPU and reload CS/DS/SS registers
}
