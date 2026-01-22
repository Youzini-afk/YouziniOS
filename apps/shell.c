#include "shell.h"

#include <stddef.h>

#include "../drivers/keyboard.h"
#include "../kernel/ports.h"
#include "../kernel/terminal.h"
#include "../lib/string.h"

#define SHELL_INPUT_MAX 256

static void shell_prompt(void) { terminal_write_colored("youzini> ", COLOR_LIGHT_CYAN, COLOR_BLACK); }

static void shell_help(void) {
    terminal_writeln("Commands:");
    terminal_writeln("  help        - show this help");
    terminal_writeln("  clear       - clear screen");
    terminal_writeln("  version     - show version");
    terminal_writeln("  echo <text> - print text");
    terminal_writeln("  reboot      - reboot (optional)");
}

static void shell_version(void) { terminal_writeln("YouziniOS v0.1 (Stage 2C)"); }

static void shell_reboot(void) {
    terminal_writeln("Rebooting...");
    outb(0x64, 0xFE);
    for (;;) {
        __asm__ volatile("hlt");
    }
}

static void read_line(char* buf, size_t cap) {
    size_t len = 0;
    buf[0] = '\0';

    while (1) {
        int c = keyboard_getchar();
        if (c < 0) {
            __asm__ volatile("hlt");
            continue;
        }

        char ch = (char)c;

        if (ch == '\r') continue;

        if (ch == '\n') {
            terminal_putchar('\n');
            buf[len] = '\0';
            return;
        }

        if (ch == '\b') {
            if (len > 0) {
                len--;
                buf[len] = '\0';
                terminal_putchar('\b');
            }
            continue;
        }

        if (len + 1 >= cap) {
            continue;
        }

        buf[len++] = ch;
        buf[len] = '\0';
        terminal_putchar(ch);
    }
}

static const char* skip_spaces(const char* s) {
    while (*s == ' ' || *s == '\t') s++;
    return s;
}

static void exec_command(const char* line) {
    line = skip_spaces(line);
    if (*line == '\0') return;

    if (strcmp(line, "help") == 0) {
        shell_help();
        return;
    }

    if (strcmp(line, "clear") == 0) {
        terminal_clear();
        return;
    }

    if (strcmp(line, "version") == 0) {
        shell_version();
        return;
    }

    if (strcmp(line, "reboot") == 0) {
        shell_reboot();
        return;
    }

    if (strncmp(line, "echo", 4) == 0 && (line[4] == '\0' || line[4] == ' ' || line[4] == '\t')) {
        const char* text = skip_spaces(line + 4);
        terminal_writeln(text);
        return;
    }

    terminal_write_colored("Unknown command: ", COLOR_LIGHT_RED, COLOR_BLACK);
    terminal_writeln(line);
}

void shell_run(void) {
    __asm__ volatile("sti");

    terminal_writeln("");
    terminal_writeln("Type 'help' for commands.");
    terminal_writeln("");

    char line[SHELL_INPUT_MAX];
    while (1) {
        shell_prompt();
        read_line(line, sizeof(line));
        exec_command(line);
    }
}

