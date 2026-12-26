#ifndef CPU_PIC_H               // Prevent multiple inclusion of pic.h
#define CPU_PIC_H               // Mark CPU_PIC_H as defined

#include "common/types.h"       // Include uint8_t type

#define PIC1_COMMAND 0x20       // I/O port to send commands to Master PIC (IRQ 0..7)
#define PIC1_DATA    0x21       // I/O port to read/write data & masks on Master PIC
#define PIC2_COMMAND 0xA0       // I/O port to send commands to Slave PIC (IRQ 8..15)
#define PIC2_DATA    0xA1       // I/O port to read/write data & masks on Slave PIC

#define PIC_EOI      0x20       // Command code meaning "End of Interrupt" (ready for next IRQ)

void pic_remap(void);                   // Move IRQs 0..15 from vectors 8..15 to 32..47
void pic_send_eoi(uint8_t irq);         // Tell the PIC(s) we finished handling an IRQ
void pic_set_mask(uint8_t irq_line);    // Disable (mute) a specific hardware IRQ line
void pic_clear_mask(uint8_t irq_line);  // Enable (unmute) a specific hardware IRQ line

#endif                          // End of CPU_PIC_H header guard
