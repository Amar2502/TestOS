#ifndef DRIVERS_TIMER_H
#define DRIVERS_TIMER_H

#include "common/types.h"

#define PIT_BASE_FREQ 1193180

void timer_init(uint32_t frequency_hz);
uint32_t timer_get_ticks(void);
uint32_t timer_get_seconds(void);

#endif
