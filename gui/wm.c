#include "wm.h"

#include <stddef.h>

#include "event.h"
#include "graphics.h"
#include "theme.h"

#define WM_MAX_WINDOWS 16

static window_t* g_windows[WM_MAX_WINDOWS];
static int g_count = 0;
static window_t* g_focused = NULL;

static uint8_t g_prev_buttons = 0;

static int g_dragging = 0;
static window_t* g_drag_win = NULL;
static int g_drag_off_x = 0;
static int g_drag_off_y = 0;

static int g_close_armed = 0;
static window_t* g_close_win = NULL;

static void bring_to_front(window_t* win) {
    if (!win || g_count <= 1) return;
    int idx = -1;
    for (int i = 0; i < g_count; i++) {
        if (g_windows[i] == win) {
            idx = i;
            break;
        }
    }
    if (idx < 0 || idx == g_count - 1) return;
    for (int i = idx; i < g_count - 1; i++) g_windows[i] = g_windows[i + 1];
    g_windows[g_count - 1] = win;
}

static void focus_window(window_t* win) {
    if (g_focused == win) return;
    if (g_focused) {
        window_set_focus(g_focused, 0);
        event_t e = {.type = EVENT_WINDOW_BLUR, .window = g_focused};
        event_push(&e);
    }
    g_focused = win;
    if (g_focused) {
        window_set_focus(g_focused, 1);
        event_t e = {.type = EVENT_WINDOW_FOCUS, .window = g_focused};
        event_push(&e);
    }
}

void wm_init(void) {
    g_count = 0;
    g_focused = NULL;
    g_prev_buttons = 0;
    g_dragging = 0;
    g_drag_win = NULL;
    g_close_armed = 0;
    g_close_win = NULL;
}

int wm_add_window(window_t* win) {
    if (!win) return 0;
    if (g_count >= WM_MAX_WINDOWS) return 0;
    g_windows[g_count++] = win;
    focus_window(win);
    bring_to_front(win);
    return 1;
}

void wm_remove_window(window_t* win) {
    if (!win) return;
    int idx = -1;
    for (int i = 0; i < g_count; i++) {
        if (g_windows[i] == win) {
            idx = i;
            break;
        }
    }
    if (idx < 0) return;
    for (int i = idx; i < g_count - 1; i++) g_windows[i] = g_windows[i + 1];
    g_count--;

    if (g_focused == win) {
        g_focused = NULL;
        if (g_count > 0) focus_window(g_windows[g_count - 1]);
    }
}

void wm_draw_all(void) {
    const theme_t* t = theme_get();
    fill_screen(t->desktop_bg);
    for (int i = 0; i < g_count; i++) {
        window_draw(g_windows[i]);
    }
}

window_t* wm_get_window_at(int x, int y) {
    for (int i = g_count - 1; i >= 0; i--) {
        if (window_contains(g_windows[i], x, y)) return g_windows[i];
    }
    return NULL;
}

int wm_handle_mouse(int x, int y, uint8_t buttons) {
    int changed = 0;

    int left_down = (buttons & 0x01) != 0;
    int left_was_down = (g_prev_buttons & 0x01) != 0;
    int left_pressed = left_down && !left_was_down;
    int left_released = !left_down && left_was_down;

    if (left_pressed) {
        window_t* hit = wm_get_window_at(x, y);
        if (hit) {
            focus_window(hit);
            bring_to_front(hit);
            changed = 1;

            if (window_close_contains(hit, x, y)) {
                g_close_armed = 1;
                g_close_win = hit;
            } else if ((hit->flags & WINDOW_DRAGGABLE) && window_titlebar_contains(hit, x, y)) {
                g_dragging = 1;
                g_drag_win = hit;
                g_drag_off_x = x - hit->x;
                g_drag_off_y = y - hit->y;
            }
        }
    }

    if (g_dragging && g_drag_win && left_down) {
        int nx = x - g_drag_off_x;
        int ny = y - g_drag_off_y;
        if (nx != g_drag_win->x || ny != g_drag_win->y) {
            window_move(g_drag_win, nx, ny);
            changed = 1;
        }
    }

    if (left_released) {
        if (g_dragging) {
            g_dragging = 0;
            g_drag_win = NULL;
        }

        if (g_close_armed && g_close_win) {
            if (window_close_contains(g_close_win, x, y)) {
                window_t* to_close = g_close_win;
                g_close_armed = 0;
                g_close_win = NULL;
                wm_remove_window(to_close);
                window_destroy(to_close);
                changed = 1;
            } else {
                g_close_armed = 0;
                g_close_win = NULL;
            }
        }
    }

    g_prev_buttons = buttons;
    return changed;
}

window_t* wm_get_focus(void) { return g_focused; }

void wm_set_focus(window_t* win) {
    if (!win) return;
    focus_window(win);
    bring_to_front(win);
}

static uint8_t button_mask_for(const event_t* ev) {
    if (!ev) return 0;
    return ev->button;
}

int wm_handle_event(const event_t* ev) {
    rect_t dummy;
    return wm_handle_event_dirty(ev, &dummy);
}

int wm_handle_event_dirty(const event_t* ev, rect_t* out_dirty) {
    if (out_dirty) *out_dirty = rect_make(0, 0, 0, 0);
    if (!ev) return 0;

    int changed = 0;

    if (ev->type == EVENT_WINDOW_CLOSE && ev->window) {
        rect_t r = window_rect(ev->window);
        wm_remove_window(ev->window);
        window_destroy(ev->window);
        if (out_dirty) *out_dirty = r;
        return 1;
    }

    if (ev->type == EVENT_WINDOW_FOCUS || ev->type == EVENT_WINDOW_BLUR) {
        if (ev->window) {
            if (out_dirty) *out_dirty = window_rect(ev->window);
            return 1;
        }
        return 0;
    }

    if (ev->type == EVENT_MOUSE_DOWN && (button_mask_for(ev) & 0x01)) {
        window_t* hit = wm_get_window_at(ev->x, ev->y);
        if (hit) {
            rect_t before = window_rect(hit);
            wm_set_focus(hit);
            rect_t after = window_rect(hit);
            if (out_dirty) *out_dirty = rect_union(before, after);
            changed = 1;

            if (window_close_contains(hit, ev->x, ev->y)) {
                g_close_armed = 1;
                g_close_win = hit;
            } else if ((hit->flags & WINDOW_DRAGGABLE) && window_titlebar_contains(hit, ev->x, ev->y)) {
                g_dragging = 1;
                g_drag_win = hit;
                g_drag_off_x = ev->x - hit->x;
                g_drag_off_y = ev->y - hit->y;
            }
        }
        return changed;
    }

    if (ev->type == EVENT_MOUSE_MOVE) {
        if (g_dragging && g_drag_win) {
            if ((ev->buttons & 0x01) == 0) {
                g_dragging = 0;
                g_drag_win = NULL;
                return 0;
            }

            rect_t oldr = window_rect(g_drag_win);
            int nx = ev->x - g_drag_off_x;
            int ny = ev->y - g_drag_off_y;
            if (nx != g_drag_win->x || ny != g_drag_win->y) {
                window_move(g_drag_win, nx, ny);
                rect_t newr = window_rect(g_drag_win);
                if (out_dirty) *out_dirty = rect_union(oldr, newr);
                changed = 1;
            }
        }
        return changed;
    }

    if (ev->type == EVENT_MOUSE_UP && (button_mask_for(ev) & 0x01)) {
        if (g_dragging) {
            g_dragging = 0;
            g_drag_win = NULL;
        }

        if (g_close_armed && g_close_win) {
            window_t* armed = g_close_win;
            g_close_armed = 0;
            g_close_win = NULL;

            if (window_close_contains(armed, ev->x, ev->y)) {
                event_t e = {.type = EVENT_WINDOW_CLOSE, .window = armed};
                event_push(&e);
                if (out_dirty) *out_dirty = window_rect(armed);
                changed = 1;
            }
        }

        return changed;
    }

    return 0;
}
