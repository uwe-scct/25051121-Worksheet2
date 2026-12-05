#ifndef INCLUDE_IO_H
#define INCLUDE_IO_H

#include "drivers/types.h"

/* outb: send a byte to an I/O port */
void outb(u16int port, u8int data);

/* outw: send a 16-bit word to an I/O port */
void outw(u16int port, u16int data);

/* inb: read a byte from an I/O port */
u8int inb(u16int port);

#endif /* INCLUDE_IO_H */
