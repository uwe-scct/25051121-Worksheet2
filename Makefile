# Recipes start with ">" instead of a TAB, so copy/paste can never break them.
.RECIPEPREFIX := >

# Which test kernel to build (see source/kmain.c): 0, 1, 2 or 3
DEMO   ?= 3
# 1 = GRUB Legacy (worksheet default). Use GRUB=2 on your own PC (see tutorial)
GRUB   ?= 1
STAGE2 ?= /opt/os/stage2_eltorito

OBJECTS = source/loader.o \
          source/kmain.o \
          source/functions.o \
          source/kstring.o \
          source/terminal.o \
          drivers/io.o \
          drivers/frame_buffer.o \
          drivers/hardware_interrupt_enabler.o \
          drivers/interrupt_asm.o \
          drivers/interrupt_handlers.o \
          drivers/interrupts.o \
          drivers/keyboard.o \
          drivers/pic.o

CC      = gcc
CFLAGS  = -I. -m32 -ffreestanding -nostdlib -nostdinc -fno-builtin \
          -fno-stack-protector -fno-pie -fno-pic -fcf-protection=none \
          -fno-asynchronous-unwind-tables -nostartfiles -nodefaultlibs \
          -Wall -Wextra -Werror -c
LDFLAGS = -T ./source/link.ld -melf_i386
AS      = nasm
ASFLAGS = -f elf

all: kernel.elf

kernel.elf: $(OBJECTS)
> ld $(LDFLAGS) $(OBJECTS) -o kernel.elf

# kmain.o depends on which DEMO is selected, so changing DEMO rebuilds it
.demo-$(DEMO):
> rm -f .demo-*
> touch $@

source/kmain.o: source/kmain.c .demo-$(DEMO)
> $(CC) $(CFLAGS) -DDEMO=$(DEMO) $< -o $@

iso/boot/grub/stage2_eltorito:
> cp $(STAGE2) $@

ifeq ($(GRUB),2)
os.iso: kernel.elf
> mkdir -p grub2/boot/grub
> cp kernel.elf grub2/boot/kernel.elf
> printf 'set timeout=0\nset default=0\nmenuentry "os" {\n  multiboot /boot/kernel.elf\n  boot\n}\n' > grub2/boot/grub/grub.cfg
> grub-mkrescue -o os.iso grub2
else
os.iso: kernel.elf iso/boot/grub/stage2_eltorito
> cp kernel.elf iso/boot/kernel.elf
> genisoimage -R \
>     -b boot/grub/stage2_eltorito \
>     -no-emul-boot \
>     -boot-load-size 4 \
>     -A os \
>     -input-charset utf8 \
>     -quiet \
>     -boot-info-table \
>     -o os.iso \
>     iso
endif

# Task 1/2: headless run, CPU trace goes to logQ.txt. Stop with Ctrl-C.
run: os.iso
> qemu-system-i386 -nographic -boot d -cdrom os.iso -m 32 -d cpu -D logQ.txt

# Task 3 and worksheet part 2: curses mode so the framebuffer is shown.
# Quit: type 'shutdown' in the OS, or  telnet localhost 45454  then  quit
run-curses: os.iso
> qemu-system-i386 -display curses \
>     -monitor telnet::45454,server,nowait \
>     -boot d -cdrom os.iso -m 32 \
>     -no-reboot \
>     -D logQ.txt

%.o: %.c
> $(CC) $(CFLAGS) $< -o $@

%.o: %.s
> $(AS) $(ASFLAGS) $< -o $@

clean:
> rm -rf source/*.o drivers/*.o kernel.elf os.iso iso/boot/kernel.elf logQ.txt .demo-* grub2

.PHONY: all run run-curses clean
