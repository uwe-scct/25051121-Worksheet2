; Generic interrupt handler stubs
section .text

extern interrupt_handler

; For interrupts where the CPU does NOT push an error code
%macro no_error_code_interrupt_handler 1
global interrupt_handler_%1
interrupt_handler_%1:
    push dword 0                    ; push 0 as a fake error code
    push dword %1                   ; push the interrupt number
    jmp  common_interrupt_handler   ; jump to the common handler
%endmacro

; For interrupts where the CPU already pushed an error code
%macro error_code_interrupt_handler 1
global interrupt_handler_%1
interrupt_handler_%1:
    push dword %1                   ; push the interrupt number
    jmp  common_interrupt_handler   ; jump to the common handler
%endmacro

common_interrupt_handler:
    ; save the registers
    push eax
    push ebx
    push ecx
    push edx
    push ebp
    push esi
    push edi

    ; call the C function (its arguments are the things we just pushed)
    call interrupt_handler

    ; restore the registers
    pop edi
    pop esi
    pop ebp
    pop edx
    pop ecx
    pop ebx
    pop eax

    ; pop the interrupt number and the error code
    add esp, 8

    ; return to the code that got interrupted
    iret

no_error_code_interrupt_handler 0    ; divide error
error_code_interrupt_handler    13   ; general protection fault
error_code_interrupt_handler    14   ; page fault
no_error_code_interrupt_handler 33   ; keyboard (IRQ1 + 0x20)
