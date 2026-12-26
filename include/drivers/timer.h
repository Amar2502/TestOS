#ifndef DRIVERS_TIMER_H         // Prevent multiple inclusion of timer.h
#define DRIVERS_TIMER_H         // Mark DRIVERS_TIMER_H as defined

#include "common/types.h"       // Include uint32_t type

#define PIT_BASE_FREQ 1193180   // Hardware clock rate of the 8253/8254 PIT chip (~1.19 MHz)

void     timer_init(uint32_t frequency_hz); // Configure PIT hardware frequency and enable IRQ 0
uint32_t timer_get_ticks(void);             // Return total number of timer ticks since boot
uint32_t timer_get_seconds(void);           // Return system uptime in whole seconds

#endif                          // End of DRIVERS_TIMER_H header guard
