#ifndef INCLUDE_INTERRUPTS_H
#define INCLUDE_INTERRUPTS_H

#include "drivers/types.h"

struct IDT {
    u16int size;
    u32int address;
} __attribute__((packed));

struct IDTDescriptor {
    /* The lowest 32 bits */
    u16int offset_low;        /* offset bits 0..15 */
    u16int segment_selector;  /* a code segment selector in GDT or LDT */
    /* The highest 32 bits */
    u8int  reserved;          /* Just 0. */
    u8int  type_and_attr;     /* type and attributes */
    u16int offset_high;       /* offset bits 16..31 */
} __attribute__((packed));

/* Pushed by common_interrupt_handler. The LAST register pushed (edi)
   sits at the LOWEST address, so it must be the FIRST struct member. */
struct cpu_state {
    u32int edi;
    u32int esi;
    u32int ebp;
    u32int edx;
    u32int ecx;
    u32int ebx;
    u32int eax;
} __attribute__((packed));

struct stack_state {
    u32int error_code;
    u32int eip;
    u32int cs;
    u32int eflags;
} __attribute__((packed));

void interrupt_handler(struct cpu_state cpu, u32int interrupt,
                       struct stack_state stack);
void interrupts_install_idt(void);

/* Wrappers around ASM. */
void load_idt(u32int idt_address);
void interrupt_handler_0(void);
void interrupt_handler_13(void);
void interrupt_handler_14(void);
void interrupt_handler_33(void);

#endif /* INCLUDE_INTERRUPTS_H */
