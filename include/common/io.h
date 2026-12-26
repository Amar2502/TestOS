#ifndef COMMON_IO_H             // Prevent multiple inclusion of io.h
#define COMMON_IO_H             // Mark COMMON_IO_H as defined

#include "common/types.h"       // Include fixed-width integer types (uint8_t, uint16_t)

/* Send 1 byte (8 bits) of data to a specific hardware I/O port */
static inline void outb(uint16_t port, uint8_t val) {
	__asm__ volatile ("outb %b0, %w1" : : "a"(val), "Nd"(port)); // Put val in AL, port in DX, execute outb
}

/* Send 2 bytes (16-bit word) of data to a specific hardware I/O port */
static inline void outw(uint16_t port, uint16_t val) {
	__asm__ volatile ("outw %w0, %w1" : : "a"(val), "Nd"(port)); // Put val in AX, port in DX, execute outw
}

/* Read 1 byte (8 bits) of data from a specific hardware I/O port */
static inline uint8_t inb(uint16_t port) {
	uint8_t ret;                                                    // Variable to store the byte read from hardware
	__asm__ volatile ("inb %w1, %b0" : "=a"(ret) : "Nd"(port));    // Read from port in DX into AL (ret)
	return ret;                                                     // Return the received byte
}

/* Create a tiny delay (~1-4 microseconds) so slow legacy chips (like PIC) can catch up */
static inline void io_wait(void) {
	outb(0x80, 0);                  // Writing 0 to unused POST port 0x80 burns 1 I/O bus cycle
}

#endif                          // End of COMMON_IO_H header guard
