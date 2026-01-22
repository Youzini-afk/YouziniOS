#pragma once

#include <stdint.h>

#include "window.h"
#include "event.h"
#include "rect.h"

void wm_init(void);
int wm_add_window(window_t* win);
void wm_remove_window(window_t* win);

void wm_draw_all(void);
window_t* wm_get_window_at(int x, int y);
window_t* wm_get_focus(void);
void wm_set_focus(window_t* win);

/* buttons: bit0=L bit1=R bit2=M */
int wm_handle_mouse(int x, int y, uint8_t buttons);
int wm_handle_event(const event_t* ev);
int wm_handle_event_dirty(const event_t* ev, rect_t* out_dirty);
