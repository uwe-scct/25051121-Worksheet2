
# UFCFWK-15-2 Operating Systems: Worksheet 2 (Starting a Tiny OS, Inputs & Interrupts)

## Overview

This repository contains a small 32-bit x86 operating system ("Tiny OS") that is booted from scratch by GRUB inside the QEMU emulator. It was developed on the Linux server environment (`csctcloud.uwe.ac.uk`) with NASM, GCC (`-m32`, freestanding) and GNU `ld`. There is no C library and no operating system underneath: the kernel is a multiboot-compliant ELF file written in assembler and C, loaded by GRUB at 1 MB, and it drives the hardware directly.

Worksheet 2 is covered in two parts:

- **Part 1 (Starting a Tiny OS):** boot a minimal kernel, call C from assembler, and write a framebuffer driver.
- **Part 2 (Inputs & Interrupts):** program the PIC and IDT, handle keyboard interrupts, build an input buffer with `getc()` / `readline()`, and implement a small shell.

The project layout is:

```
Worksheet 2/
├── Makefile
├── README.md
├── drivers/     frame_buffer, io, pic, interrupts, keyboard, types, ...
├── source/      loader.s, link.ld, kmain.c, functions, kstring, terminal
└──iso/boot/grub/   menu.lst, stage2_eltorito

```

One `kmain.c` contains four test kernels chosen at build time with `DEMO`:

| `DEMO` | Test kernel | Used for |
|---|---|---|
| `0` | C functions and framebuffer API test | Part 1, Tasks 2 and 3 |
| `1` | Keyboard echo drawn directly by the interrupt handler | Part 2, Task 1 |
| `2` | `getc()` / `readline()` test | Part 2, Task 2 |
| `3` (default) | The terminal | Part 2, Task 3 |

---

## Build System (`Makefile`)

The `Makefile` builds `kernel.elf`, copies it into the `iso/` directory tree, creates `os.iso` with `genisoimage`, and runs it in QEMU. Recipe lines are prefixed with `>` (`.RECIPEPREFIX`) instead of a TAB so the file cannot be broken by copy-paste.

`OBJECTS` lists every object file. `source/loader.o` is deliberately **first**, so the multiboot header ends up at the very start of the kernel file where GRUB expects it:

```makefile
OBJECTS = source/loader.o \
          source/kmain.o \
          ...
```

<img width="627" height="284" alt="image" src="https://github.com/user-attachments/assets/2d4c1117-51a5-4951-ad66-e49e0336c4ae" />


The C flags make GCC produce code that can run with no operating system underneath it: `-m32` (32-bit), `-ffreestanding -nostdlib -nostdinc` (no C library or headers), `-fno-stack-protector -fno-pie -fno-pic` (no features that need runtime support), and `-Wall -Wextra -Werror` (warnings are errors). The linker uses the custom script `source/link.ld`.

<img width="784" height="154" alt="image" src="https://github.com/user-attachments/assets/54ef0bf2-cea9-4d60-83a9-a7e6dc0716ed" />


`DEMO` selects which test kernel is compiled. `kmain.o` depends on a stamp file `.demo-<n>`, so changing `DEMO` always rebuilds it:

```makefile
source/kmain.o: source/kmain.c .demo-$(DEMO)
> $(CC) $(CFLAGS) -DDEMO=$(DEMO) $< -o $@
```

<img width="512" height="52" alt="image" src="https://github.com/user-attachments/assets/b6b36451-66f6-4d9d-b3d4-f2c714f32952" />


The ISO rule copies `kernel.elf` into `iso/boot/` and builds a bootable CD image with GRUB Legacy's `stage2_eltorito` boot file (the `GRUB=2` branch builds it with `grub-mkrescue` instead):

<img width="1229" height="439" alt="image" src="https://github.com/user-attachments/assets/958357a7-51be-4928-8a88-c9a526e407b3" />


Two run targets are provided. `make run` boots headless and writes a CPU trace to `logQ.txt`. `make run-curses` boots in QEMU's curses display so the text framebuffer is shown, and opens a monitor on telnet port 45454 so QEMU can be quit from a second terminal:

<img width="862" height="270" alt="image" src="https://github.com/user-attachments/assets/99442252-8253-4a62-ab2f-0c781416d32f" />


<img width="1645" height="490" alt="image" src="https://github.com/user-attachments/assets/7d109203-552b-4d8d-806b-9c6f64cd64d1" />


---

# Part 1: Starting a Tiny OS

## Task 1: Booting the Smallest OS

### How the machine boots the kernel

GRUB loads `kernel.elf` at 1 MB (`0x00100000`), because addresses below 1 MB are used by GRUB, the BIOS and memory-mapped I/O. Before jumping to the kernel, GRUB looks for a **multiboot header**: three 32-bit values, the magic number `0x1BADB002`, flags and a checksum chosen so that `magic + flags + checksum = 0`. This is how GRUB knows it is jumping into an operating system and not random data. After the jump, the OS has full control of the machine, with no stack and no C library.

The first instructions of the kernel are the header followed by the entry label `loader`, which stores `0xCAFEBABE` in `EAX`:

```asm
dd MAGIC_NUMBER
dd FLAGS
dd CHECKSUM

loader:
    mov eax, 0xCAFEBABE
```

<img width="762" height="171" alt="image" src="https://github.com/user-attachments/assets/ff34d635-7d1b-4139-850b-8bb855cf4e30" />


### Linker script (`link.ld`)

A normal link would place code at a default address that is unusable here. The linker script sets the load address to 1 MB, aligns each section to 4 KB, collects `.text`, `.rodata`, `.data` and `.bss` from all object files, discards compiler metadata, and names `loader` as the entry symbol with `ENTRY(loader)`. Because `loader.o` is linked first, its `.text` section (which starts with the multiboot header) is at the very start of the output file.

<img width="821" height="183" alt="image" src="https://github.com/user-attachments/assets/bf1aff53-ec4b-4a31-a673-5ab164805622" />


### GRUB configuration (`menu.lst`)

`menu.lst` tells GRUB Legacy which kernel to load. `timeout=0` boots immediately and `kernel /boot/kernel.elf` names the file inside the ISO:

<img width="362" height="142" alt="image" src="https://github.com/user-attachments/assets/cdd46264-5169-4cb4-a325-b9bc42580a7d" />


### Booting and verifying `EAX`

`make run` builds `os.iso` and boots it in QEMU with `-d cpu -D logQ.txt`, which writes the CPU register state to a log file. Because the kernel loops forever (or, in later tasks, waits for input), the run is ended with `Ctrl-C`:

<img width="595" height="603" alt="image" src="https://github.com/user-attachments/assets/e7df75ec-a77f-466f-b72e-0a8ca5001acd" />


Searching the log for the value written by the kernel proves the machine booted into the kernel and executed `mov eax, 0xCAFEBABE`:

```bash
grep -i "eax=cafebabe" logQ.txt | head -3
```

<img width="825" height="31" alt="image" src="https://github.com/user-attachments/assets/53da52c2-037b-44d2-89c3-0fd3ea4d54ee" />


---

## Task 2: Calling C from Assembler

### Setting up a stack

C functions need a stack for arguments, return addresses and local variables. `loader.s` reserves 4 KB in the `.bss` section with `resb` and, at the start of `loader`, points `ESP` at the **top** of that block because the x86 stack grows downward:

```asm
kernel_stack:
    resb KERNEL_STACK_SIZE

...
    mov esp, kernel_stack + KERNEL_STACK_SIZE
```

<img width="831" height="85" alt="image" src="https://github.com/user-attachments/assets/a639f5c1-a946-4ad3-80d9-60524e1d051d" />


The loader also installs its own Global Descriptor Table (null, code `0x08`, data `0x10`, each covering 4 GB) with `lgdt`, performs a far jump to reload `CS`, reloads the data segment registers, and finally transfers control to C with `call kmain`. If `kmain` ever returned, the loader would spin in `.loop`. `mov eax, 0xCAFEBABE` is kept at the top of `loader` so the Task 1 check still works on the full kernel.

<img width="869" height="353" alt="image" src="https://github.com/user-attachments/assets/4099e0fe-a93d-4ea0-aa7c-38dd34c8e20e" />


### C functions

`extern kmain` in the assembler file links it to the C function `kmain` in `source/kmain.c`. The C calling convention (`cdecl`) passes arguments on the stack, returns values in `EAX`, and lets the callee freely overwrite `EAX`, `ECX` and `EDX`. `sum_of_three` comes from the book. `max_of_three`, `factorial` and `is_prime` are additional functions written for this worksheet:

```c
s32int sum_of_three(s32int arg1, s32int arg2, s32int arg3)
{
    return arg1 + arg2 + arg3;
}
```

<img width="1025" height="830" alt="image" src="https://github.com/user-attachments/assets/cf768817-16fb-4739-8db7-204f998dc7a0" />


`kmain` (with `DEMO=0`) calls each function and prints the result to the screen:

<img width="761" height="305" alt="image" src="https://github.com/user-attachments/assets/d884caba-c87c-497c-b142-f6d6e3305f39" />


### Running it

`make run-curses DEMO=0` shows the results of the calls: `sum_of_three(1, 2, 3) = 6`, `max_of_three(4, 99, 7) = 99`, `factorial(10) = 3628800`, `is_prime(97) = 1` and `is_prime(91) = 0`.

📸 **SCREENSHOT P1T2-E** — terminal: `make clean && make run-curses DEMO=0`, showing the function results

![P1T2-E DEMO 0 output](screenshots/P1T2-E.png)

---

## Task 3: Framebuffer Driver

### Memory-mapped I/O and I/O ports

The text-mode screen is 80 columns by 25 rows. It is **memory-mapped**: each cell is a 16-bit value at address `0x000B8000` onward, where the low byte is the ASCII character and the high byte is the colour (`background << 4 | foreground`). Writing `0x410F` to the first cell shows a white `A` on a black background.

The blinking cursor is controlled through **I/O ports**: the position is sent as two bytes through port `0x3D4` (command: 14 for the high byte, 15 for the low byte) and port `0x3D5` (data). C cannot emit the `in` and `out` instructions, so `drivers/io.s` provides assembler wrappers `outb`, `outw` and `inb` that C calls using the normal calling convention.

📸 **SCREENSHOT P1T3-A** — `drivers/frame_buffer.c`, **lines 4–14** (framebuffer address, ports and driver state)

![P1T3-A framebuffer constants](screenshots/P1T3-A.png)

```c
static void update_cursor(void)
{
    u16int pos = (u16int)(cursor_y * FB_COLS + cursor_x);
    outb(FB_COMMAND_PORT, FB_HIGH_BYTE_COMMAND);
    outb(FB_DATA_PORT, (u8int)((pos >> 8) & 0x00FF));
    outb(FB_COMMAND_PORT, FB_LOW_BYTE_COMMAND);
    outb(FB_DATA_PORT, (u8int)(pos & 0x00FF));
}
```

📸 **SCREENSHOT P1T3-B** — `drivers/frame_buffer.c`, **lines 16–29** (`make_cell` and `update_cursor`)

![P1T3-B update_cursor](screenshots/P1T3-B.png)

📸 **SCREENSHOT P1T3-F** — `drivers/io.s`, **lines 4–13** (`outb`) and **lines 26–33** (`inb`)

![P1T3-F io.s](screenshots/P1T3-F.png)

### Scrolling and writing characters

When output passes the last row, `scroll` copies every row up by one and blanks the bottom row. `fb_write_char` handles newline, backspace, tab and automatic line wrap, then stores the character in the cell under the cursor and advances the cursor:

📸 **SCREENSHOT P1T3-C** — `drivers/frame_buffer.c`, **lines 32–41** (`scroll`)

![P1T3-C scroll](screenshots/P1T3-C.png)

📸 **SCREENSHOT P1T3-D** — `drivers/frame_buffer.c`, **lines 103–127** (`fb_write_char`)

![P1T3-D fb_write_char](screenshots/P1T3-D.png)

### The 2D API

The driver is exposed as a two-dimensional API in `drivers/frame_buffer.h`: `fb_move(x, y)` positions the cursor, `fb_set_color(fg, bg)` sets the text colour, `fb_clear()` clears the screen, and `fb_write_char`, `fb_write_string`, `fb_write_int`, `fb_write_uint` and `fb_write_hex` print characters, strings and numbers. `fb_write_cell(x, y, c, fg, bg)` writes a single cell at a position without moving the cursor, and `fb_newline` and `fb_backspace` are used by the keyboard code in Part 2.

📸 **SCREENSHOT P1T3-E** — `drivers/frame_buffer.h`, **lines 1–33** (the full API)

![P1T3-E frame_buffer.h](screenshots/P1T3-E.png)

### Test kernel

`DEMO=0` exercises the whole API: a blue title bar, formatted numbers (positive, negative and hexadecimal), all 16 background colours, a label placed with `fb_move(30, 14)`, a single cell in the bottom-left corner, and a loop that prints 12 lines to force the screen to scroll.

📸 **SCREENSHOT P1T3-G** — `source/kmain.c`, **lines 56–75** (palette, `fb_move` and scrolling test)

![P1T3-G kmain framebuffer test](screenshots/P1T3-G.png)

📸 **SCREENSHOT P1T3-H** — terminal: `make clean && make run-curses DEMO=0`, showing the whole screen (colours, positioned label, scrolled text)

![P1T3-H DEMO 0 full screen](screenshots/P1T3-H.png)

---

# Part 2: Inputs & Interrupts

## Task 1: Displaying Keyboard Input via Interrupts

### The interrupt chain

A key press follows this path:

1. The keyboard controller raises **IRQ1** on the **PIC** (Programmable Interrupt Controller).
2. By default the PIC maps IRQ0–7 to CPU vectors 8–15, which collide with CPU exceptions. `pic_remap` reprograms both PICs (master and slave) with four initialisation words (ICW1–ICW4) so IRQs start at vector `0x20`. The keyboard (IRQ1) therefore arrives as **interrupt 33**.
3. The CPU looks up entry 33 in the **IDT** (Interrupt Descriptor Table).
4. The assembler stub `interrupt_handler_33` pushes a fake error code and the interrupt number, and jumps to `common_interrupt_handler`.
5. `common_interrupt_handler` saves all registers and calls the C function `interrupt_handler`. The values just pushed form its arguments (`struct cpu_state`, interrupt number, `struct stack_state`). Afterwards it restores the registers, discards the interrupt number and error code, and returns with `iret`.
6. In C, the handler reads the scan code from port `0x60`, converts it to ASCII and handles it. `pic_acknowledge` then sends the end-of-interrupt command (`0x20`); without it the PIC would never deliver another keyboard interrupt.

### PIC setup

📸 **SCREENSHOT P2T1-A** — `drivers/pic.c`, **lines 10–47** (`pic_remap` and `pic_acknowledge`)

![P2T1-A pic.c](screenshots/P2T1-A.png)

### IDT setup

The IDT has 256 descriptors of 8 bytes. Each descriptor stores the handler address split into a low and high half, the code segment selector `0x08` (defined by the GDT in `loader.s`), and the type/attribute byte `0x8E` (present, privilege level 0, 32-bit interrupt gate). `lidt` is given a pointer to a structure holding the table address and its **limit**, which must be `size - 1`.

After loading the IDT and remapping the PIC, every IRQ except the keyboard is masked (`0xFD` on the master PIC, `0xFF` on the slave). Without this, the timer (IRQ0) would fire as soon as interrupts are enabled, find no handler and crash the machine.

```c
idt.address = (u32int)&idt_descriptors;
idt.size    = (u16int)(sizeof(idt_descriptors) - 1);
load_idt((u32int)&idt);
pic_remap(PIC_1_OFFSET, PIC_2_OFFSET);
outb(PIC_1_DATA, 0xFD);
outb(PIC_2_DATA, 0xFF);
```

📸 **SCREENSHOT P2T1-B** — `drivers/interrupts.c`, **lines 13–46** (`interrupts_init_descriptor` and `interrupts_install_idt`)

![P2T1-B IDT setup](screenshots/P2T1-B.png)

### Assembler stubs

A pair of NASM macros generates one stub per interrupt number. Some CPU exceptions (13 and 14) already push an error code; for the others, the stub pushes a zero so the stack layout is identical for every handler:

```asm
%macro no_error_code_interrupt_handler 1
global interrupt_handler_%1
interrupt_handler_%1:
    push dword 0
    push dword %1
    jmp  common_interrupt_handler
%endmacro
```

📸 **SCREENSHOT P2T1-C** — `drivers/interrupt_asm.s`, **lines 7–54** (macros, common handler, instantiations)

![P2T1-C interrupt_asm.s](screenshots/P2T1-C.png)

### The C interrupt handler

For the keyboard interrupt, the handler loops while the controller's output buffer has data (bit 0 of port `0x64`). Each iteration reads a scan code (`keyboard_read_scan_code`), converts it to ASCII (`keyboard_process_scan_code`), and ignores key releases and unknown keys (which return `0`). In echo mode (`DEMO=1`) the character is drawn straight from the handler: backspace calls `fb_backspace`, enter calls `fb_newline`, and anything else calls `fb_write_char`. Every character is also stored in the input buffer for `getc()` (Task 2). Finally the interrupt is acknowledged. CPU exceptions 0, 13 and 14 print a red error screen showing the exception number, error code and `EIP`, then halt.

📸 **SCREENSHOT P2T1-D** — `drivers/interrupts.c`, **lines 66–103** (`interrupt_handler`)

![P2T1-D interrupt_handler](screenshots/P2T1-D.png)

### Scan code conversion

The keyboard sends **scan codes** (set 1), not ASCII. Two lookup tables (one normal, one for Shift held) map scan codes `0x00–0x39` to characters; key releases (bit 7 set) are ignored. The `0xE0` prefix used by extended keys such as the arrows is detected and both bytes are skipped, and the two Shift keys update a `shift_down` flag.

📸 **SCREENSHOT P2T1-E** — `drivers/keyboard.c`, **lines 14–29** (scan code tables)

![P2T1-E scan code tables](screenshots/P2T1-E.png)

📸 **SCREENSHOT P2T1-F** — `drivers/keyboard.c`, **lines 45–78** (`keyboard_scan_code_to_ascii` and `keyboard_process_scan_code`)

![P2T1-F scan code conversion](screenshots/P2T1-F.png)

### Running it

`make run-curses DEMO=1` prints a banner and then echoes everything typed. Letters, digits, Shift, Backspace and Enter all work.

📸 **SCREENSHOT P2T1-G** — terminal: `make clean && make run-curses DEMO=1`, with some typed text (including a backspace and a new line)

![P2T1-G keyboard echo](screenshots/P2T1-G.png)

---

## Task 2: Input Buffer API

### Circular buffer

Keys typed while the kernel is busy must not be lost, so the interrupt handler stores them in a 256-byte **circular buffer**. `kb_head` is where the handler writes the next character and `kb_tail` is where the reader takes the next one. The buffer is empty when `head == tail` and full when `head + 1 == tail`, so 255 of the 256 slots are usable. The size is a power of two, so wrapping around is a cheap `& 255` instead of a modulo.

📸 **SCREENSHOT P2T2-A** — `drivers/keyboard.c`, **lines 10–12** (buffer size and mask) and **lines 35–37** (buffer, head and tail)

![P2T2-A buffer definition](screenshots/P2T2-A.png)

```c
s32int keyboard_buffer_put(u8int c)
{
    u32int next = (kb_head + 1u) & KB_BUFFER_MASK;
    if (next == kb_tail) {
        return -1;              /* full: drop the key */
    }
    kb_buffer[kb_head] = c;
    kb_head = next;             /* publish only AFTER the data is stored */
    return 0;
}
```

### Synchronisation and overflow

Only the interrupt handler ever changes `kb_head`, and only the reader ever changes `kb_tail`; both are `volatile`, and `head` is advanced only after the byte has been stored. With exactly one producer and one consumer, this is safe without locks. If the buffer is full, a new key is dropped rather than overwriting unread input.

📸 **SCREENSHOT P2T2-B** — `drivers/keyboard.c`, **lines 83–105** (`keyboard_buffer_put` and `getc_nonblock`)

![P2T2-B put and nonblocking get](screenshots/P2T2-B.png)

### `getc()`

`getc()` removes and returns one character. If the buffer is empty it **sleeps** instead of spinning: it disables interrupts, re-checks the buffer, and if it is still empty executes `sti; hlt`. The `sti` instruction only takes effect after the following instruction, so no interrupt can slip in between the check and the `hlt`, and the key press that wakes the CPU is handled immediately. `getc_nonblock()` is the non-blocking variant and returns `-1` when there is nothing to read.

📸 **SCREENSHOT P2T2-C** — `drivers/keyboard.c`, **lines 107–125** (`getc`)

![P2T2-C getc](screenshots/P2T2-C.png)

### `readline()`

`readline(buf, size)` reads characters with `getc()` until Enter, echoing each one to the screen and storing it in the caller's buffer. Backspace removes the previous character but never deletes past the start of the line. Control characters are ignored. Once the line is `size - 1` characters long, further keys are dropped so the buffer can never overflow, and the string is always null-terminated. The return value is the line length.

📸 **SCREENSHOT P2T2-D** — `drivers/keyboard.c`, **lines 127–158** (`readline`)

![P2T2-D readline](screenshots/P2T2-D.png)

### Running it

`make run-curses DEMO=2` repeatedly prompts with `type>` and prints what was typed along with its length. To test the safety limits, type a line longer than 63 characters (the extra characters are ignored), and test Backspace at the start of a line.

📸 **SCREENSHOT P2T2-E** — terminal: `make clean && make run-curses DEMO=2`, with a normal line, a backspace edit, and a line longer than 63 characters

![P2T2-E DEMO 2](screenshots/P2T2-E.png)

---

## Task 3: Terminal

### Command table and parsing

The terminal displays the prompt `myos> `, reads a line with `readline()`, splits it into a command and its arguments, looks the command up in a table, and calls its handler. Commands are stored in an array of `struct command` entries holding a name, a function pointer and a help string, so adding a command only needs a new table row:

```c
struct command {
    const char *name;
    void (*function)(char *args);
    const char *description;
};
```

📸 **SCREENSHOT P2T3-A** — `source/terminal.c`, **lines 13–17** (`struct command`) and **lines 122–132** (command table)

![P2T3-A command table](screenshots/P2T3-A.png)

`split_token` skips leading spaces, ends the first word with a `'\0'` in place, and returns a pointer to the remaining text. The same helper parses both the command name and numeric arguments:

📸 **SCREENSHOT P2T3-B** — `source/terminal.c`, **lines 22–43** (`split_token`)

![P2T3-B split_token](screenshots/P2T3-B.png)

`terminal_execute` ignores empty lines, searches the table with `k_strcmp`, and prints `Unknown command` followed by a hint for anything it does not recognise:

📸 **SCREENSHOT P2T3-C** — `source/terminal.c`, **lines 148–166** (`terminal_execute`)

![P2T3-C terminal_execute](screenshots/P2T3-C.png)

`terminal_run` prints a banner and loops forever: prompt in green, `readline`, `terminal_execute`.

📸 **SCREENSHOT P2T3-D** — `source/terminal.c`, **lines 168–186** (`terminal_run`)

![P2T3-D terminal_run](screenshots/P2T3-D.png)

### Commands

| Command | Behaviour |
|---|---|
| `help` | lists every command with its description |
| `echo [text]` | prints the text |
| `clear` | clears the screen |
| `version` | prints the OS version |
| `sum a b c` | adds three whole numbers using the C function `sum_of_three` |
| `color fg bg` | changes text and background colour (values 0–15) |
| `shutdown` | disables interrupts and powers QEMU off |

Numeric arguments are validated by `k_parse_int` (a hand-written parser, since there is no C library) so bad input prints a usage message instead of misbehaving. `shutdown` writes the ACPI power-off value to the QEMU power-management ports, which makes QEMU exit, and falls back to halting the CPU:

📸 **SCREENSHOT P2T3-E** — `source/terminal.c`, **lines 109–120** (`cmd_shutdown`)

![P2T3-E cmd_shutdown](screenshots/P2T3-E.png)

### Running it

`make run-curses` boots the terminal. The session below exercises every command and the error paths: `help`, `echo hi there`, `sum 1 2 3`, `sum 1 2` (usage message), `color 14 1`, `version`, `clear`, an unknown command such as `foo`, and an empty line.

📸 **SCREENSHOT P2T3-F** — terminal: a `myos>` session showing `help`, `echo`, `sum`, `color`, an unknown command and an empty line

![P2T3-F terminal session](screenshots/P2T3-F.png)

📸 **SCREENSHOT P2T3-G** — terminal: the `shutdown` command and QEMU exiting back to the shell prompt

![P2T3-G shutdown](screenshots/P2T3-G.png)

---

## Differences from the Worksheet Code

The code in the worksheet handouts needed a number of changes to build and run correctly on the lab server:

| Worksheet code | Problem | Change made |
|---|---|---|
| Includes `"type.h"` but the file is created as `types.h` | file not found | all code uses `drivers/types.h` |
| `idt.size = sizeof(...)` | the IDT limit register holds *size − 1* | `sizeof(...) - 1` |
| Only IRQ1 unmasked after `pic_remap` restores the old masks | timer interrupt can fire with no handler | mask all IRQs except the keyboard |
| `interrupt_handler_14` declared but never defined | link error if used | handlers for 0, 13 and 14 defined |
| `cpu_state` fields in order `eax … edi` | `edi` is pushed last so it sits at the lowest address | field order reversed |
| `buffer_index` incremented for every scan code | not a real buffer | proper circular buffer with head and tail |
| `telnet::75454` | TCP ports are at most 65535 | `45454` |
| `-serial mon:stdio` together with curses | both fight over the terminal | removed |
| CFLAGS without `-fno-pie` etc. | modern GCC emits position-independent code that does not link freestanding | added `-ffreestanding -fno-pie -fno-pic -fcf-protection=none -fno-asynchronous-unwind-tables` |
| Makefile `clean` removed `ios/boot/kernel.elf` | typo | `iso/boot/kernel.elf` |
| Reliance on GRUB's own GDT | its contents are not guaranteed | own GDT in `loader.s` |
| No Shift key handling | cannot type capitals or symbols | Shift state handled, extended `0xE0` keys ignored |

---

## Problems Encountered

📝 **TODO (write 2–4 bullets in your own words):** for example the `missing separator` Makefile error caused by pasting shell commands into a file, building in the wrong directory, or anything that went wrong when booting in QEMU, and how you fixed each one.
