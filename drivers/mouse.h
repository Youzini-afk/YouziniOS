#pragma once

#include <stdint.h>

void mouse_init(void);

int mouse_get_x(void);
int mouse_get_y(void);
uint8_t mouse_get_buttons(void); /* bit0=L, bit1=R, bit2=M */

