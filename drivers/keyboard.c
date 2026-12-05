#include "drivers/keyboard.h"
#include "drivers/io.h"
#include "drivers/frame_buffer.h"

#define KEYBOARD_DATA_PORT 0x60
#define SC_LSHIFT          0x2A
#define SC_RSHIFT          0x36
#define SC_EXTENDED        0xE0

/* Circular buffer. The size MUST be a power of two (we use & instead of %). */
#define KB_BUFFER_SIZE 256u
#define KB_BUFFER_MASK (KB_BUFFER_SIZE - 1u)

/* US QWERTY, scan code set 1. Index = scan code. 0 = no character. */
static const char scancode_normal[KEYBOARD_TABLE_SIZE] = {
    0, 27, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', '\b', /* 0x00-0x0E */
    '\t', 'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']', '\n',  /* 0x0F-0x1C */
    0, 'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', '\'', '`',          /* 0x1D-0x29 */
    0, '\\', 'z', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '/', 0,            /* 0x2A-0x36 */
    '*', 0, ' '                                                              /* 0x37-0x39 */
};

static const char scancode_shifted[KEYBOARD_TABLE_SIZE] = {
    0, 27, '!', '@', '#', '$', '%', '^', '&', '*', '(', ')', '_', '+', '\b',
    '\t', 'Q', 'W', 'E', 'R', 'T', 'Y', 'U', 'I', 'O', 'P', '{', '}', '\n',
    0, 'A', 'S', 'D', 'F', 'G', 'H', 'J', 'K', 'L', ':', '"', '~',
    0, '|', 'Z', 'X', 'C', 'V', 'B', 'N', 'M', '<', '>', '?', 0,
    '*', 0, ' '
};

static volatile u8int shift_down = 0;
static volatile u8int extended_pending = 0;
static volatile u8int echo_enabled = 0;

static volatile u8int  kb_buffer[KB_BUFFER_SIZE];
static volatile u32int kb_head = 0; /* next slot the ISR writes   */
static volatile u32int kb_tail = 0; /* next slot getc() reads     */

/** keyboard_read_scan_code: reads a scan code (NOT an ASCII character!) */
u8int keyboard_read_scan_code(void)
{
    return inb(KEYBOARD_DATA_PORT);
}

u8int keyboard_scan_code_to_ascii(u8int scan_code)
{
    /* key releases have bit 7 set: no character */
    if (scan_code & 0x80) {
        return 0;
    }
    if (scan_code >= KEYBOARD_TABLE_SIZE) {
        return 0;
    }
    return (u8int)(shift_down ? scancode_shifted[scan_code]
                              : scancode_normal[scan_code]);
}

u8int keyboard_process_scan_code(u8int scan_code)
{
    /* 0xE0 prefixes "extended" keys (arrows, right ctrl...). Ignore both bytes. */
    if (scan_code == SC_EXTENDED) {
        extended_pending = 1;
        return 0;
    }
    if (extended_pending) {
        extended_pending = 0;
        return 0;
    }
    if (scan_code == SC_LSHIFT || scan_code == SC_RSHIFT) {
        shift_down = 1;
        return 0;
    }
    if (scan_code == (SC_LSHIFT | 0x80) || scan_code == (SC_RSHIFT | 0x80)) {
        shift_down = 0;
        return 0;
    }
    return keyboard_scan_code_to_ascii(scan_code);
}

void  keyboard_set_echo(u8int on) { echo_enabled = on; }
u8int keyboard_get_echo(void)     { return echo_enabled; }

/* Called from the interrupt handler (the only producer). */
s32int keyboard_buffer_put(u8int c)
{
    u32int next = (kb_head + 1u) & KB_BUFFER_MASK;
    if (next == kb_tail) {
        return -1;              /* full: drop the key rather than overwrite */
    }
    kb_buffer[kb_head] = c;
    kb_head = next;             /* publish only AFTER the data is stored */
    return 0;
}

/* The only consumer. Never blocks. */
s32int getc_nonblock(void)
{
    u8int c;
    if (kb_head == kb_tail) {
        return -1;
    }
    c = kb_buffer[kb_tail];
    kb_tail = (kb_tail + 1u) & KB_BUFFER_MASK;
    return (s32int)c;
}

char getc(void)
{
    s32int c;
    for (;;) {
        c = getc_nonblock();
        if (c >= 0) {
            return (char)c;
        }
        /* Nothing there. Sleep until the next interrupt. cli first so a key
           cannot arrive between the check and the hlt; "sti; hlt" is safe
           because sti only takes effect after the NEXT instruction. */
        __asm__ volatile("cli" ::: "memory");
        if (kb_head == kb_tail) {
            __asm__ volatile("sti; hlt" ::: "memory");
        } else {
            __asm__ volatile("sti" ::: "memory");
        }
    }
}

u32int readline(char *buf, u32int size)
{
    u32int len = 0;
    char c;

    if (buf == 0 || size == 0) {
        return 0;
    }
    for (;;) {
        c = getc();
        if (c == '\n') {
            fb_newline();
            break;
        }
        if (c == '\b') {
            if (len > 0) {          /* never delete past the start of the line */
                len--;
                fb_backspace();
            }
            continue;
        }
        if (c < ' ') {
            continue;               /* ignore tab, escape and other control keys */
        }
        if (len + 1 < size) {       /* keep room for the terminating '\0' */
            buf[len++] = c;
            fb_write_char(c);
        }                           /* else: line full, silently drop the key */
    }
    buf[len] = '\0';
    return len;
}
