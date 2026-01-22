#pragma once

#include "event.h"
#include "rect.h"

int event_dispatch(const event_t* ev);
int event_process_all(void);
int event_process_all_dirty(rect_t* out_dirty);
