#ifndef DRIVERS_KEYBOARD_H
#define DRIVERS_KEYBOARD_H

#include "common/types.h"

void keyboard_init(void);
int  keyboard_has_char(void);
char keyboard_getchar(void);

#endif
