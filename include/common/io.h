#ifndef COMMON_IO_H
#define COMMON_IO_H

#include "common/types.h"

/* Write an 8-bit byte to an x86 I/O port */
static inline void outb(uint16_t port, uint8_t val) {
	__asm__ volatile ("outb %b0, %w1" : : "a"(val), "Nd"(port));
}

/* Write a 16-bit word to an x86 I/O port */
static inline void outw(uint16_t port, uint16_t val) {
	__asm__ volatile ("outw %w0, %w1" : : "a"(val), "Nd"(port));
}

/* Read an 8-bit byte from an x86 I/O port */
static inline uint8_t inb(uint16_t port) {
	uint8_t ret;
	__asm__ volatile ("inb %w1, %b0" : "=a"(ret) : "Nd"(port));
	return ret;
}

/* Short I/O delay (~1-4 microseconds) for legacy hardware such as the 8259 PIC */
static inline void io_wait(void) {
	outb(0x80, 0);
}

#endif
