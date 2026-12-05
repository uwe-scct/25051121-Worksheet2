#include "drivers/types.h"
#include "drivers/frame_buffer.h"
#include "drivers/interrupts.h"
#include "drivers/hardware_interrupt_enabler.h"
#include "drivers/keyboard.h"
#include "source/functions.h"
#include "source/terminal.h"

/* Which test kernel to build:
 *   0 = part 1: C functions + framebuffer API test
 *   1 = part 2, task 1: keyboard echo straight from the interrupt handler
 *   2 = part 2, task 2: getc()/readline() test
 *   3 = part 2, task 3: the terminal (default)
 * Set with:  make clean && make run-curses DEMO=1
 */
#ifndef DEMO
#define DEMO 3
#endif

#if DEMO == 0 || DEMO == 1
static void halt_forever(void)
{
    for (;;) {
        __asm__ volatile("hlt");
    }
}
#endif

#if DEMO == 0
static void demo_functions_and_framebuffer(void)
{
    u32int i;

    fb_clear();
    fb_set_color(WHITE, BLUE);
    fb_write_string("  Worksheet 2 part 1 - C functions and framebuffer API  ");
    fb_set_color(LIGHT_GREY, BLACK);
    fb_write_string("\n\n");

    fb_write_string("sum_of_three(1, 2, 3)   = ");
    fb_write_int(sum_of_three(1, 2, 3));
    fb_write_string("\nmax_of_three(4, 99, 7)  = ");
    fb_write_int(max_of_three(4, 99, 7));
    fb_write_string("\nfactorial(10)           = ");
    fb_write_uint(factorial(10));
    fb_write_string("\nis_prime(97)            = ");
    fb_write_int(is_prime(97));
    fb_write_string("\nis_prime(91)            = ");
    fb_write_int(is_prime(91));
    fb_write_string("\nnegative number         = ");
    fb_write_int(-12345);
    fb_write_string("\nhex number              = ");
    fb_write_hex(0xCAFEBABE);
    fb_write_string("\n\n");

    for (i = 0; i < 16; i++) {                 /* colour palette */
        fb_set_color(WHITE, (u8int)i);
        fb_write_string("  ");
    }
    fb_set_color(LIGHT_GREY, BLACK);
    fb_write_string("\n");

    fb_move(30, 14);                           /* cursor positioning */
    fb_set_color(YELLOW, RED);
    fb_write_string(" fb_move(30, 14) ");
    fb_write_cell(0, 24, '*', BLACK, LIGHT_GREEN); /* corner cell */

    fb_move(0, 16);
    fb_set_color(LIGHT_CYAN, BLACK);
    fb_write_string("Scrolling test: 12 more lines follow...\n");
    for (i = 1; i <= 12; i++) {
        fb_write_string("line ");
        fb_write_uint(i);
        fb_write_char('\n');
    }
    fb_set_color(LIGHT_GREY, BLACK);
    halt_forever();
}
#endif

#if DEMO == 2
static void demo_readline(void)
{
    char line[64];
    u32int len;

    fb_clear();
    fb_write_string("getc()/readline() test. Lines are limited to 63 characters.\n");
    for (;;) {
        fb_write_string("type> ");
        len = readline(line, sizeof(line));
        fb_write_string("you typed (");
        fb_write_uint(len);
        fb_write_string(" chars): ");
        fb_write_string(line);
        fb_write_char('\n');
    }
}
#endif

void kmain(void)
{
#if DEMO == 0
    demo_functions_and_framebuffer();
#else
    interrupts_install_idt();
    fb_clear();
#if DEMO == 1
    fb_write_string("Keyboard echo test (drawn by the interrupt handler)\n");
    fb_write_string("Type something. Backspace and Enter work.\n\n");
    keyboard_set_echo(1);
    enable_hardware_interrupts();
    halt_forever();
#elif DEMO == 2
    enable_hardware_interrupts();
    demo_readline();
#else
    enable_hardware_interrupts();
    terminal_run();
#endif
#endif
}
