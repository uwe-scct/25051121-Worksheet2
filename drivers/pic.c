#include "drivers/pic.h"
#include "drivers/io.h"

/* a write to port 0x80 takes about 1us: gives old PICs time to settle */
static void io_wait(void)
{
    outb(0x80, 0);
}

void pic_remap(s32int offset1, s32int offset2)
{
    u8int mask1 = inb(PIC_1_DATA); /* save the current masks */
    u8int mask2 = inb(PIC_2_DATA);

    /* ICW1: start the initialisation sequence (cascade mode) */
    outb(PIC_1_COMMAND, PIC_ICW1_INIT | PIC_ICW1_ICW4); io_wait();
    outb(PIC_2_COMMAND, PIC_ICW1_INIT | PIC_ICW1_ICW4); io_wait();

    /* ICW2: the new interrupt vector offsets */
    outb(PIC_1_DATA, (u8int)offset1); io_wait();
    outb(PIC_2_DATA, (u8int)offset2); io_wait();

    /* ICW3: master has a slave on IRQ2 (bit 2); slave's cascade identity is 2 */
    outb(PIC_1_DATA, 4); io_wait();
    outb(PIC_2_DATA, 2); io_wait();

    /* ICW4: 8086 mode */
    outb(PIC_1_DATA, PIC_ICW4_8086); io_wait();
    outb(PIC_2_DATA, PIC_ICW4_8086); io_wait();

    /* restore the saved masks */
    outb(PIC_1_DATA, mask1);
    outb(PIC_2_DATA, mask2);
}

void pic_acknowledge(u32int interrupt)
{
    if (interrupt < PIC_1_OFFSET || interrupt > PIC_2_END) {
        return;
    }
    if (interrupt < PIC_2_OFFSET) {
        outb(PIC_1_COMMAND, PIC_ACKNOWLEDGE);
    } else {
        outb(PIC_2_COMMAND, PIC_ACKNOWLEDGE);
        outb(PIC_1_COMMAND, PIC_ACKNOWLEDGE);
    }
}
