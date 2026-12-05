#include "source/terminal.h"
#include "source/kstring.h"
#include "source/functions.h"
#include "drivers/frame_buffer.h"
#include "drivers/keyboard.h"
#include "drivers/io.h"
#include "drivers/hardware_interrupt_enabler.h"

#define LINE_MAX_LENGTH 128
#define OS_VERSION      "TinyOS v0.1 (UFCFWK-15-2 worksheet 2)"
#define PROMPT          "myos> "

struct command {
    const char *name;
    void (*function)(char *args);
    const char *description;
};

static u8int text_fg = LIGHT_GREY;
static u8int text_bg = BLACK;

/* Split off the first space-separated word of s. Writes a '\0' after it and
   sets *rest to the first non-space character after that. */
static char *split_token(char *s, char **rest)
{
    char *start;
    while (*s == ' ') {
        s++;
    }
    start = s;
    while (*s && *s != ' ') {
        s++;
    }
    if (*s) {
        *s = '\0';
        s++;
    }
    while (*s == ' ') {
        s++;
    }
    *rest = s;
    return start;
}

static void cmd_help(char *args);

static void cmd_echo(char *args)
{
    fb_write_string(args);
    fb_write_char('\n');
}

static void cmd_clear(char *args)
{
    (void)args;
    fb_clear();
}

static void cmd_version(char *args)
{
    (void)args;
    fb_write_string(OS_VERSION);
    fb_write_char('\n');
}

static void cmd_sum(char *args)
{
    char *rest;
    char *tok;
    s32int v[3];
    u32int i;

    for (i = 0; i < 3; i++) {
        tok = split_token(args, &rest);
        if (!k_parse_int(tok, &v[i])) {
            fb_write_string("usage: sum <a> <b> <c>   (three whole numbers)\n");
            return;
        }
        args = rest;
    }
    fb_write_string("sum_of_three = ");
    fb_write_int(sum_of_three(v[0], v[1], v[2]));
    fb_write_char('\n');
}

static void cmd_color(char *args)
{
    char *rest;
    char *tok;
    s32int fg;
    s32int bg;

    tok = split_token(args, &rest);
    if (!k_parse_int(tok, &fg) || fg < 0 || fg > 15) {
        fb_write_string("usage: color <fg 0-15> <bg 0-15>\n");
        return;
    }
    tok = split_token(rest, &rest);
    if (!k_parse_int(tok, &bg) || bg < 0 || bg > 15) {
        fb_write_string("usage: color <fg 0-15> <bg 0-15>\n");
        return;
    }
    text_fg = (u8int)fg;
    text_bg = (u8int)bg;
    fb_set_color(text_fg, text_bg);
    fb_write_string("colour changed\n");
}

static void cmd_shutdown(char *args)
{
    (void)args;
    fb_write_string("System is shutting down...\n");
    disable_hardware_interrupts();
    outw(0x604, 0x2000);    /* QEMU (new) ACPI power-off */
    outw(0xB004, 0x2000);   /* QEMU (old) / Bochs power-off */
    fb_write_string("It is now safe to power off.\n");
    for (;;) {
        __asm__ volatile("hlt");
    }
}

static const struct command commands[] = {
    { "help",     cmd_help,     "show this list of commands" },
    { "echo",     cmd_echo,     "print the text you give it" },
    { "clear",    cmd_clear,    "clear the screen" },
    { "version",  cmd_version,  "show the OS version" },
    { "sum",      cmd_sum,      "add three numbers, e.g. sum 1 2 3" },
    { "color",    cmd_color,    "set colours, e.g. color 14 1 (fg 0-15, bg 0-15)" },
    { "shutdown", cmd_shutdown, "halt the machine (quits QEMU)" },
};

#define COMMAND_COUNT (sizeof(commands) / sizeof(commands[0]))

static void cmd_help(char *args)
{
    u32int i;
    (void)args;
    fb_write_string("Available commands:\n");
    for (i = 0; i < COMMAND_COUNT; i++) {
        fb_write_string("  ");
        fb_write_string(commands[i].name);
        fb_write_string("  -  ");
        fb_write_string(commands[i].description);
        fb_write_char('\n');
    }
}

void terminal_execute(char *line)
{
    char *args;
    char *name = split_token(line, &args);
    u32int i;

    if (*name == '\0') {
        return;                         /* empty line: do nothing */
    }
    for (i = 0; i < COMMAND_COUNT; i++) {
        if (k_strcmp(name, commands[i].name) == 0) {
            commands[i].function(args);
            return;
        }
    }
    fb_write_string("Unknown command: ");
    fb_write_string(name);
    fb_write_string("\nType 'help' for a list of commands.\n");
}

void terminal_run(void)
{
    char line[LINE_MAX_LENGTH];

    fb_set_color(text_fg, text_bg);
    fb_clear();
    fb_set_color(YELLOW, BLACK);
    fb_write_string(OS_VERSION);
    fb_write_string("\nType 'help' for a list of commands.\n\n");
    fb_set_color(text_fg, text_bg);

    for (;;) {
        fb_set_color(LIGHT_GREEN, text_bg);
        fb_write_string(PROMPT);
        fb_set_color(text_fg, text_bg);
        readline(line, LINE_MAX_LENGTH);
        terminal_execute(line);
    }
}
