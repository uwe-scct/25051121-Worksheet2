#ifndef INCLUDE_FRAME_BUFFER_H
#define INCLUDE_FRAME_BUFFER_H

#include "drivers/types.h"

#define FB_COLS 80u
#define FB_ROWS 25u

/* clear the whole screen and move the cursor to (0,0) */
void fb_clear(void);

/* move the cursor to column x (0-79), row y (0-24) */
void fb_move(u16int x, u16int y);
u16int fb_get_x(void);
u16int fb_get_y(void);

/* set the colour used for all following output */
void fb_set_color(u8int fg, u8int bg);

/* write one cell at (x,y) with explicit colours; cursor is not moved */
void fb_write_cell(u16int x, u16int y, char c, u8int fg, u8int bg);

/* write at the cursor (handles '\n', '\b', '\t', wrapping and scrolling) */
void fb_write_char(char c);
void fb_write_string(const char *s);
void fb_write_int(s32int n);
void fb_write_uint(u32int n);
void fb_write_hex(u32int n);

void fb_newline(void);
void fb_backspace(void);

#endif /* INCLUDE_FRAME_BUFFER_H */
