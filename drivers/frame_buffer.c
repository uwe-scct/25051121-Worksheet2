#include "drivers/frame_buffer.h"
#include "drivers/io.h"

#define FB_ADDRESS           0x000B8000
#define FB_COMMAND_PORT      0x3D4
#define FB_DATA_PORT         0x3D5
#define FB_HIGH_BYTE_COMMAND 14
#define FB_LOW_BYTE_COMMAND  15

static volatile u16int *const fb = (volatile u16int *)FB_ADDRESS;

static u32int cursor_x = 0;
static u32int cursor_y = 0;
static u8int  current_attr = (BLACK << 4) | LIGHT_GREY;

static u16int make_cell(char c)
{
    return (u16int)(((u16int)current_attr << 8) | (u16int)(u8int)c);
}

/* tell the hardware where to draw the blinking cursor (I/O ports) */
static void update_cursor(void)
{
    u16int pos = (u16int)(cursor_y * FB_COLS + cursor_x);
    outb(FB_COMMAND_PORT, FB_HIGH_BYTE_COMMAND);
    outb(FB_DATA_PORT, (u8int)((pos >> 8) & 0x00FF));
    outb(FB_COMMAND_PORT, FB_LOW_BYTE_COMMAND);
    outb(FB_DATA_PORT, (u8int)(pos & 0x00FF));
}

/* move every row up by one and blank the last row */
static void scroll(void)
{
    u32int i;
    for (i = 0; i < (FB_ROWS - 1) * FB_COLS; i++) {
        fb[i] = fb[i + FB_COLS];
    }
    for (i = (FB_ROWS - 1) * FB_COLS; i < FB_ROWS * FB_COLS; i++) {
        fb[i] = make_cell(' ');
    }
}

void fb_clear(void)
{
    u32int i;
    for (i = 0; i < FB_ROWS * FB_COLS; i++) {
        fb[i] = make_cell(' ');
    }
    cursor_x = 0;
    cursor_y = 0;
    update_cursor();
}

void fb_move(u16int x, u16int y)
{
    cursor_x = (x < FB_COLS) ? x : FB_COLS - 1;
    cursor_y = (y < FB_ROWS) ? y : FB_ROWS - 1;
    update_cursor();
}

u16int fb_get_x(void) { return (u16int)cursor_x; }
u16int fb_get_y(void) { return (u16int)cursor_y; }

void fb_set_color(u8int fg, u8int bg)
{
    current_attr = (u8int)(((bg & 0x0F) << 4) | (fg & 0x0F));
}

void fb_write_cell(u16int x, u16int y, char c, u8int fg, u8int bg)
{
    if (x >= FB_COLS || y >= FB_ROWS) {
        return;
    }
    fb[y * FB_COLS + x] =
        (u16int)((((bg & 0x0F) << 4) | (fg & 0x0F)) << 8 | (u16int)(u8int)c);
}

void fb_newline(void)
{
    cursor_x = 0;
    cursor_y++;
    if (cursor_y >= FB_ROWS) {
        scroll();
        cursor_y = FB_ROWS - 1;
    }
    update_cursor();
}

void fb_backspace(void)
{
    if (cursor_x > 0) {
        cursor_x--;
    } else if (cursor_y > 0) {
        cursor_y--;
        cursor_x = FB_COLS - 1;
    } else {
        return;
    }
    fb[cursor_y * FB_COLS + cursor_x] = make_cell(' ');
    update_cursor();
}

void fb_write_char(char c)
{
    if (c == '\n') {
        fb_newline();
        return;
    }
    if (c == '\b') {
        fb_backspace();
        return;
    }
    if (c == '\t') {
        do {
            fb_write_char(' ');
        } while (cursor_x % 4u != 0u);
        return;
    }

    fb[cursor_y * FB_COLS + cursor_x] = make_cell(c);
    cursor_x++;
    if (cursor_x >= FB_COLS) {
        fb_newline();
        return;
    }
    update_cursor();
}

void fb_write_string(const char *s)
{
    while (*s) {
        fb_write_char(*s);
        s++;
    }
}

void fb_write_uint(u32int n)
{
    char buf[11];
    u32int i = 0;

    if (n == 0) {
        fb_write_char('0');
        return;
    }
    while (n > 0) {
        buf[i++] = (char)('0' + (n % 10));
        n /= 10;
    }
    while (i > 0) {
        fb_write_char(buf[--i]);
    }
}

void fb_write_int(s32int n)
{
    if (n < 0) {
        fb_write_char('-');
        fb_write_uint(0u - (u32int)n);
    } else {
        fb_write_uint((u32int)n);
    }
}

void fb_write_hex(u32int n)
{
    const char *digits = "0123456789ABCDEF";
    s32int shift;

    fb_write_string("0x");
    for (shift = 28; shift >= 0; shift -= 4) {
        fb_write_char(digits[(n >> shift) & 0xF]);
    }
}
