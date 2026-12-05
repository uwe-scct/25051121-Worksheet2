global loader                   ; the entry symbol for ELF
extern kmain                    ; our C entry point (source/kmain.c)

MAGIC_NUMBER      equ 0x1BADB002    ; multiboot magic number
FLAGS             equ 0x0           ; multiboot flags
CHECKSUM          equ -(MAGIC_NUMBER + FLAGS) ; magic + flags + checksum = 0
KERNEL_STACK_SIZE equ 4096          ; size of the stack in bytes

section .bss
align 4
kernel_stack:                   ; label at the start of the reserved memory
    resb KERNEL_STACK_SIZE      ; reserve 4 KB for the stack

section .data
align 8
gdt_start:
    dq 0x0000000000000000       ; null descriptor (required)
    dq 0x00CF9A000000FFFF       ; 0x08: code, base 0, limit 4 GB, ring 0
    dq 0x00CF92000000FFFF       ; 0x10: data, base 0, limit 4 GB, ring 0
gdt_end:
gdt_descriptor:
    dw gdt_end - gdt_start - 1  ; size - 1
    dd gdt_start                ; address

section .text
align 4
    dd MAGIC_NUMBER             ; multiboot header: magic,
    dd FLAGS                    ; flags,
    dd CHECKSUM                 ; and checksum

loader:                         ; entry point (see link.ld)
    mov eax, 0xCAFEBABE         ; task 1 proof: visible in the QEMU log

    mov esp, kernel_stack + KERNEL_STACK_SIZE ; point esp to the stack top

    lgdt [gdt_descriptor]       ; load our own GDT
    jmp 0x08:.reload_segments   ; far jump reloads CS with the code selector
.reload_segments:
    mov ax, 0x10                ; data selector
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax

    call kmain                  ; transfer control to C

.loop:
    jmp .loop                   ; if kmain ever returns, loop forever
