#include "event_handler.h"

#include "wm.h"

int event_dispatch(const event_t* ev) {
    if (!ev || !ev->window) return 0;
    if (!ev->window->on_event) return 0;
    return ev->window->on_event(ev->window, ev);
}

int event_process_all(void) { return event_process_all_dirty(0); }

int event_process_all_dirty(rect_t* out_dirty) {
    int dirty = 0;
    rect_t accum = rect_make(0, 0, 0, 0);

    event_t ev;
    /* 防止鼠标移动事件持续涌入导致主循环“饿死”在事件处理里 */
    int processed = 0;
    const int max_per_tick = 256;
    while (processed < max_per_tick && event_poll(&ev)) {
        processed++;

        if (ev.type == EVENT_MOUSE_MOVE || ev.type == EVENT_MOUSE_DOWN || ev.type == EVENT_MOUSE_UP ||
            ev.type == EVENT_MOUSE_CLICK) {
            ev.window = wm_get_window_at(ev.x, ev.y);
            rect_t r;
            dirty |= wm_handle_event_dirty(&ev, &r);
            if (!rect_empty(r)) accum = rect_union(accum, r);
            int handled = event_dispatch(&ev);
            dirty |= handled;
            if (ev.window) {
                rect_t wr;
                if (window_take_dirty(ev.window, &wr) && !rect_empty(wr)) {
                    accum = rect_union(accum, wr);
                    dirty = 1;
                }
            }
            continue;
        }

        if (ev.type == EVENT_KEY_DOWN || ev.type == EVENT_KEY_UP) {
            ev.window = wm_get_focus();
            int handled = event_dispatch(&ev);
            dirty |= handled;
            if (ev.window) {
                rect_t wr;
                if (window_take_dirty(ev.window, &wr) && !rect_empty(wr)) {
                    accum = rect_union(accum, wr);
                    dirty = 1;
                } else if (handled) {
                    rect_t r = window_rect(ev.window);
                    if (!rect_empty(r)) accum = rect_union(accum, r);
                }
            }
            continue;
        }

        if (ev.type == EVENT_WINDOW_CLOSE || ev.type == EVENT_WINDOW_FOCUS || ev.type == EVENT_WINDOW_BLUR) {
            rect_t r;
            dirty |= wm_handle_event_dirty(&ev, &r);
            if (!rect_empty(r)) accum = rect_union(accum, r);
            int handled = event_dispatch(&ev);
            dirty |= handled;
            if (ev.window) {
                rect_t wr;
                if (window_take_dirty(ev.window, &wr) && !rect_empty(wr)) {
                    accum = rect_union(accum, wr);
                    dirty = 1;
                }
            }
            continue;
        }
    }

    if (out_dirty) *out_dirty = accum;
    return dirty;
}
