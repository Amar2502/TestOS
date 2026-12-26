#ifndef DRIVERS_KEYBOARD_H      // Prevent multiple inclusion of keyboard.h
#define DRIVERS_KEYBOARD_H      // Mark DRIVERS_KEYBOARD_H as defined

#include "common/types.h"       // Include standard kernel types

void keyboard_init(void);       // Flush PS/2 buffer and attach keyboard handler to IRQ 1
int  keyboard_has_char(void);   // Return 1 if unread characters exist in the ring buffer, else 0
char keyboard_getchar(void);    // Pop and return the oldest character from the ring buffer

#endif                          // End of DRIVERS_KEYBOARD_H header guard
