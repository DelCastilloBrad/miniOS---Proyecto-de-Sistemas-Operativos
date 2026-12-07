CC = gcc
AS = nasm
LD = ld

CFLAGS = -m32 -std=gnu99 -ffreestanding -O2 \
         -Wall -Wextra -Werror \
         -fno-stack-protector \
         -fno-pic -fno-pie \
         -fno-asynchronous-unwind-tables \
         -fno-unwind-tables \
         -mno-mmx -mno-sse -mno-sse2

LDFLAGS = -m elf_i386 -T linker.ld

C_SOURCES = kernel/kernel.c kernel/terminal.c \
            shell/shell.c shell/keyboard.c \
            process/process.c \
            threads/threads.c threads/sync.c threads/demo.c \
            deadlock/deadlock.c \
            memory/memory.c io/io.c filesystem/filesystem.c

OBJECTS = build/boot.o $(patsubst %.c,build/%.o,$(C_SOURCES))

.PHONY: all iso run clean check

all: iso

build/boot.o: boot/boot.asm
	mkdir -p $(dir $@)
	$(AS) -f elf32 $< -o $@

build/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -Iinclude -Ishell -Iprocess -Ithreads -Ideadlock -Imemory -Iio -Ifilesystem -c $< -o $@

build/kernel.elf: $(OBJECTS) linker.ld
	$(LD) $(LDFLAGS) -o $@ $(OBJECTS)

check: build/kernel.elf
	grub-file --is-x86-multiboot build/kernel.elf

iso: check
	mkdir -p build/iso/boot/grub
	cp build/kernel.elf build/iso/boot/kernel.elf
	cp boot/grub/grub.cfg build/iso/boot/grub/grub.cfg
	grub-mkrescue -o build/minios.iso build/iso

run: iso
	qemu-system-i386 -cdrom build/minios.iso -m 128M -no-reboot -no-shutdown

clean:
	rm -rf build/