/* ============================================================================
 * kernel.c - YouziniOS 内核主程序（阶段 2B）
 * ============================================================================
 * 目标：
 * - 初始化 IDT/ISR/PIC
 * - 初始化键盘驱动
 * - 允许中断并显示键盘输入
 * ============================================================================ */

#include "idt.h"
#include "terminal.h"

#include <stddef.h>

#include "../apps/shell.h"
#include "../drivers/keyboard.h"
#include "../drivers/mouse.h"
#include "../drivers/timer.h"
#include "../gui/color.h"
#include "../gui/cursor.h"
#include "../gui/event_handler.h"
#include "../gui/event.h"
#include "../gui/graphics.h"
#include "../gui/wm.h"
#include "../gui/text.h"
#include "../gui/rect.h"
#ifdef YOUZINI_STAGE4C
#include "../gui/button.h"
#include "../gui/label.h"
#include "../gui/textbox.h"
#include "../gui/checkbox.h"
#endif

static void ok_line(const char* msg) {
    terminal_write_colored("  [OK] ", COLOR_LIGHT_GREEN, COLOR_BLACK);
    terminal_writeln(msg);
}

static int demo_on_event(window_t* win, const struct event* ev) {
    if (!win || !ev) return 0;
    if (ev->type != EVENT_KEY_DOWN) return 0;

    char c = (char)ev->key;
    if (c == '\r') return 0;

    if (c == '\b') {
        if (win->content_len > 0) {
            win->content_len--;
            win->content[win->content_len] = '\0';
            return 1;
        }
        return 0;
    }

    if (c < 32 || c > 126) return 0;
    if (win->content_len + 1 >= sizeof(win->content)) return 0;
    win->content[win->content_len++] = c;
    win->content[win->content_len] = '\0';
    return 1;
}

#ifdef YOUZINI_STAGE4C
static label_t* g_ui_status = NULL;
static textbox_t* g_ui_textbox = NULL;
static checkbox_t* g_ui_checkbox = NULL;

static void ui_update_status(const char* s) {
    if (g_ui_status) label_set_text(g_ui_status, s);
}

static void on_apply_clicked(button_t* b) {
    (void)b;
    const char* txt = textbox_get_text(g_ui_textbox);
    if (txt && txt[0]) ui_update_status(txt);
    else ui_update_status("(empty)");
}

static void on_checkbox_changed(checkbox_t* cb, int checked) {
    (void)cb;
    ui_update_status(checked ? "Checkbox: ON" : "Checkbox: OFF");
}
#endif

void kernel_main(void) {
#ifdef YOUZINI_STAGE3A
    graphics_init();

    /* 简单测试图形 */
    fill_screen(COLOR_DARK_GREY);
    fill_rect(60, 60, 220, 140, COLOR_BLUE);
    draw_rect(60, 60, 220, 140, COLOR_WHITE);
    draw_line(0, 0, graphics_width() - 1, graphics_height() - 1, COLOR_GREEN);
    draw_circle(graphics_width() / 2, graphics_height() / 2, 80, COLOR_RED);

    for (;;) {
        __asm__ volatile("hlt");
    }
#elif defined(YOUZINI_STAGE3B)
    graphics_init();
    text_init();

    text_set_color(COLOR_WHITE, COLOR_DARK_GREY);
    text_println("========================================");
    text_println("            YouziniOS 3B Text           ");
    text_println("========================================");
    text_println("");

    text_set_color(COLOR_GREEN, COLOR_DARK_GREY);
    text_println("[OK] Font loaded");
    text_println("[OK] Text rendering enabled");
    text_println("");

    text_set_color(COLOR_YELLOW, COLOR_DARK_GREY);
    text_println("Color test: WHITE / RED / GREEN / BLUE");

    text_set_color(COLOR_WHITE, COLOR_DARK_GREY);
    text_print("WHITE ");
    text_set_color(COLOR_RED, COLOR_DARK_GREY);
    text_print("RED ");
    text_set_color(COLOR_GREEN, COLOR_DARK_GREY);
    text_print("GREEN ");
    text_set_color(COLOR_BLUE, COLOR_DARK_GREY);
    text_println("BLUE");

    text_set_color(COLOR_WHITE, COLOR_DARK_GREY);
    text_println("");
    text_println("Scroll test (printing many lines)...");
    for (int i = 0; i < 40; i++) {
        text_print("Line ");
        /* 仅做简单数字输出 */
        char num[4];
        num[0] = (char)('0' + (i / 10));
        num[1] = (char)('0' + (i % 10));
        num[2] = '\0';
        text_print(num);
        text_println(" : The quick brown fox jumps over the lazy dog.");
    }

    for (;;) {
        __asm__ volatile("hlt");
    }
#elif defined(YOUZINI_STAGE3C)
    graphics_init();
    text_init();

    text_set_color(COLOR_WHITE, COLOR_DARK_GREY);
    text_println("========================================");
    text_println("            YouziniOS 3C Mouse           ");
    text_println("========================================");
    text_println("");

    idt_init();
    text_set_color(COLOR_GREEN, COLOR_DARK_GREY);
    text_println("[OK] IDT initialized");

    keyboard_init();
    text_println("[OK] Keyboard initialized");

    mouse_init();
    text_println("[OK] Mouse initialized");

    cursor_init();
    text_println("[OK] Cursor initialized");

    text_set_color(COLOR_YELLOW, COLOR_DARK_GREY);
    text_println("");
    text_println("Move mouse to see cursor.");

    __asm__ volatile("sti");

    for (;;) {
        cursor_update();
        __asm__ volatile("hlt");
    }
#elif defined(YOUZINI_STAGE4A)
    graphics_init();
    graphics_use_backbuffer(1);

    idt_init();
    keyboard_init();
    mouse_init();
    __asm__ volatile("sti");

    wm_init();

    window_t* w1 = window_create(60, 60, 360, 240, "Welcome");
    window_t* w2 = window_create(140, 120, 420, 260, "Drag me");
    window_t* w3 = window_create(220, 180, 320, 200, "Click to focus");
    wm_add_window(w1);
    wm_add_window(w2);
    wm_add_window(w3);

    wm_draw_all();
    graphics_present();
    cursor_init();

    for (;;) {
        int changed = wm_handle_mouse(mouse_get_x(), mouse_get_y(), mouse_get_buttons());
        if (changed) {
            wm_draw_all();
            graphics_present();
            cursor_init();
        }
        cursor_update();
        __asm__ volatile("hlt");
    }
#elif defined(YOUZINI_STAGE4B)
    graphics_init();
    graphics_use_backbuffer(1);

    idt_init();
    keyboard_init();
    mouse_init();
    timer_init(30);
    __asm__ volatile("sti");

    event_init();
    wm_init();

    window_t* w1 = window_create(60, 60, 360, 220, "Focused window receives keys");
    window_t* w2 = window_create(140, 120, 440, 260, "Click to focus, type to input");
    window_t* w3 = window_create(220, 180, 320, 200, "Drag me (less flicker)");
    if (w1) w1->on_event = demo_on_event;
    if (w2) w2->on_event = demo_on_event;
    if (w3) w3->on_event = demo_on_event;
    wm_add_window(w1);
    wm_add_window(w2);
    wm_add_window(w3);

    rect_t dirty = rect_make(0, 0, 0, 0);
    int need_redraw = 1;
    uint32_t last_tick = timer_ticks();

    for (;;) {
        uint32_t now = timer_ticks();

        event_pump_devices();

        rect_t r = rect_make(0, 0, 0, 0);
        need_redraw |= event_process_all_dirty(&r);
        if (!rect_empty(r)) dirty = rect_union(dirty, r);

        cursor_update();

        /* Draw at most once per tick; still stay responsive to input between ticks */
        if (now == last_tick) {
            __asm__ volatile("hlt");
            continue;
        }
        last_tick = now;

        if (!need_redraw) continue;

        /* 如果没拿到具体脏矩形（比如键盘输入导致内容变化），就全屏重绘 */
        if (rect_empty(dirty)) dirty = rect_make(0, 0, graphics_width(), graphics_height());
        dirty = rect_clamp_to_screen(dirty, graphics_width(), graphics_height());

        graphics_set_clip(dirty.x, dirty.y, dirty.w, dirty.h);
        wm_draw_all();
        graphics_reset_clip();

        graphics_present_rect(dirty.x, dirty.y, dirty.w, dirty.h);
        cursor_init();

        dirty = rect_make(0, 0, 0, 0);
        need_redraw = 0;
    }
#elif defined(YOUZINI_STAGE4C)
    graphics_init();
    graphics_use_backbuffer(1);

    idt_init();
    keyboard_init();
    mouse_init();
    timer_init(30);
    event_init();
    wm_init();

    window_t* w = window_create(80, 60, 560, 360, "YouziniOS UI Controls");
    wm_add_window(w);

    label_t* title = label_create(12, 12, "Stage 4C - Widgets Demo");
    if (title) label_set_color(title, COLOR_WHITE);

    g_ui_status = label_create(12, 36, "Status: ready");
    if (g_ui_status) label_set_color(g_ui_status, COLOR_YELLOW);

    label_t* l1 = label_create(12, 72, "TextBox:");
    if (l1) label_set_color(l1, COLOR_WHITE);

    g_ui_textbox = textbox_create(88, 68, 320, 28);
    if (g_ui_textbox) textbox_set_text(g_ui_textbox, "hello");
    if (w && g_ui_textbox) {
        w->focused_widget = (struct widget*)g_ui_textbox;
        g_ui_textbox->focused = 1;
    }

    g_ui_checkbox = checkbox_create(12, 112, "Enable feature");
    if (g_ui_checkbox) checkbox_set_onchange(g_ui_checkbox, on_checkbox_changed);

    button_t* apply = button_create(12, 148, 140, 32, "Apply");
    if (apply) button_set_onclick(apply, on_apply_clicked);

    label_t* hint = label_create(12, 196, "Click textbox and type. Click Apply to copy to status.");
    if (hint) label_set_color(hint, COLOR_CYAN);

    if (w) {
        if (title) window_add_widget(w, (struct widget*)title);
        if (g_ui_status) window_add_widget(w, (struct widget*)g_ui_status);
        if (l1) window_add_widget(w, (struct widget*)l1);
        if (g_ui_textbox) window_add_widget(w, (struct widget*)g_ui_textbox);
        if (g_ui_checkbox) window_add_widget(w, (struct widget*)g_ui_checkbox);
        if (apply) window_add_widget(w, (struct widget*)apply);
        if (hint) window_add_widget(w, (struct widget*)hint);
    }

    /* Show the first frame even if the timer IRQ isn't working yet. */
    wm_draw_all();
    graphics_present();
    cursor_init();
    cursor_update();

    __asm__ volatile("sti");

    rect_t dirty = rect_make(0, 0, 0, 0);
    int need_redraw = 1;
    uint32_t last_tick = timer_ticks();

    for (;;) {
        uint32_t now = timer_ticks();

        event_pump_devices();

        rect_t r = rect_make(0, 0, 0, 0);
        need_redraw |= event_process_all_dirty(&r);
        if (!rect_empty(r)) dirty = rect_union(dirty, r);

        cursor_update();

        if (now == last_tick) {
            __asm__ volatile("hlt");
            continue;
        }
        last_tick = now;

        if (!need_redraw) continue;

        if (rect_empty(dirty)) dirty = rect_make(0, 0, graphics_width(), graphics_height());
        dirty = rect_clamp_to_screen(dirty, graphics_width(), graphics_height());

        graphics_set_clip(dirty.x, dirty.y, dirty.w, dirty.h);
        wm_draw_all();
        graphics_reset_clip();

        graphics_present_rect(dirty.x, dirty.y, dirty.w, dirty.h);
        cursor_init();

        dirty = rect_make(0, 0, 0, 0);
        need_redraw = 0;
    }
#else
    terminal_initialize();

    terminal_write_colored("========================================\n", COLOR_CYAN, COLOR_BLACK);
    terminal_write_colored("          YouziniOS Kernel v0.1         \n", COLOR_WHITE, COLOR_BLACK);
    terminal_write_colored("========================================\n", COLOR_CYAN, COLOR_BLACK);
    terminal_writeln("");

    idt_init();
    ok_line("IDT initialized");

    keyboard_init();
    ok_line("Keyboard initialized");

    terminal_writeln("");
    terminal_write_colored("  System Ready\n", COLOR_LIGHT_GREEN, COLOR_BLACK);

    shell_run();
#endif
}
