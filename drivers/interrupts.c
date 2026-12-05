#include "drivers/interrupts.h"
#include "drivers/pic.h"
#include "drivers/io.h"
#include "drivers/frame_buffer.h"
#include "drivers/keyboard.h"

#define INTERRUPTS_DESCRIPTOR_COUNT 256
#define INTERRUPTS_KEYBOARD         33

static struct IDTDescriptor idt_descriptors[INTERRUPTS_DESCRIPTOR_COUNT];
static struct IDT idt;

static void interrupts_init_descriptor(s32int index, u32int address)
{
    idt_descriptors[index].offset_low  = (u16int)(address & 0xFFFF);
    idt_descriptors[index].offset_high = (u16int)((address >> 16) & 0xFFFF);
    idt_descriptors[index].segment_selector = 0x08; /* kernel code segment (see loader.s) */
    idt_descriptors[index].reserved = 0x00;
    /*
     * type_and_attr:
     *  bit 7     P    present (1)
     *  bits 6-5  DPL  privilege level allowed to call it (0)
     *  bit 4     S    0 for interrupt gates
     *  bits 3-0  type 0xE = 32-bit interrupt gate
     */
    idt_descriptors[index].type_and_attr = (u8int)((0x01 << 7) | (0x00 << 5) | 0x0E);
}

void interrupts_install_idt(void)
{
    interrupts_init_descriptor(0,  (u32int)interrupt_handler_0);
    interrupts_init_descriptor(13, (u32int)interrupt_handler_13);
    interrupts_init_descriptor(14, (u32int)interrupt_handler_14);
    interrupts_init_descriptor(INTERRUPTS_KEYBOARD, (u32int)interrupt_handler_33);

    idt.address = (u32int)&idt_descriptors;
    idt.size    = (u16int)(sizeof(idt_descriptors) - 1); /* limit = size - 1 */
    load_idt((u32int)&idt);

    pic_remap(PIC_1_OFFSET, PIC_2_OFFSET);

    /* Mask EVERYTHING except the keyboard (IRQ1). An unmasked timer (IRQ0)
       with no handler would crash the machine as soon as we enable interrupts. */
    outb(PIC_1_DATA, 0xFD);
    outb(PIC_2_DATA, 0xFF);
}

/* Something went badly wrong in the CPU: show it and stop. */
static void fatal_exception(u32int interrupt, struct stack_state *stack)
{
    fb_set_color(WHITE, RED);
    fb_write_string("\n*** CPU EXCEPTION ");
    fb_write_uint(interrupt);
    fb_write_string("  error=");
    fb_write_hex(stack->error_code);
    fb_write_string("  eip=");
    fb_write_hex(stack->eip);
    fb_write_string(" ***");
    for (;;) {
        __asm__ volatile("cli; hlt");
    }
}

/* Interrupt handlers ****************************************************/

void interrupt_handler(__attribute__((unused)) struct cpu_state cpu,
                       u32int interrupt,
                       struct stack_state stack)
{
    u8int input;
    u8int ascii;

    switch (interrupt) {
    case INTERRUPTS_KEYBOARD:
        while (inb(0x64) & 1) {                    /* output buffer full? */
            input = keyboard_read_scan_code();     /* 1. read the scan code */
            ascii = keyboard_process_scan_code(input); /* 2. convert (0 = ignore) */
            if (ascii != 0) {
                if (keyboard_get_echo()) {         /* demo 1: draw it right here */
                    if (ascii == '\b') {
                        fb_backspace();
                    } else if (ascii == '\n') {
                        fb_newline();
                    } else {
                        fb_write_char((char)ascii);
                    }
                }
                keyboard_buffer_put(ascii);        /* store it for getc() */
            }
        }
        pic_acknowledge(interrupt);                /* tell the PIC we are done */
        break;

    case 0:
    case 13:
    case 14:
        fatal_exception(interrupt, &stack);
        break;

    default:
        break;
    }
}
