#ifndef INCLUDE_KEYBOARD_H
#define INCLUDE_KEYBOARD_H

#include "drivers/types.h"

#define KEYBOARD_MAX_ASCII 83
#define KEYBOARD_TABLE_SIZE 0x3A   /* scan codes 0x00..0x39 are mapped */

/* ---- low level (used by the interrupt handler) ---- */
u8int keyboard_read_scan_code(void);
u8int keyboard_scan_code_to_ascii(u8int scan_code);   /* 0 = no character */
u8int keyboard_process_scan_code(u8int scan_code);    /* + shift / 0xE0 state */

/* echo mode: 1 = interrupt handler draws typed characters itself (demo 1) */
void  keyboard_set_echo(u8int on);
u8int keyboard_get_echo(void);

/* ---- input buffer (circular) ---- */
s32int keyboard_buffer_put(u8int c);  /* ISR side: 0 ok, -1 buffer full */
s32int getc_nonblock(void);           /* -1 if empty, else the character */
char   getc(void);                    /* blocks (sleeps) until a key arrives */
u32int readline(char *buf, u32int size); /* reads a line, returns its length */

#endif /* INCLUDE_KEYBOARD_H */
