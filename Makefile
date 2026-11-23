CC=i686-elf-gcc
all:
	nasm -f elf32 boot.asm -o build/boot.o
	nasm -f elf32 interrupt/isr.asm -o build/isr.o

	$(CC) -ffreestanding -m32 -c kernel/kernel.c -o build/kernel.o
	$(CC) -ffreestanding -m32 -c kernel/stdlib.c -o build/stdlib.o
	$(CC) -ffreestanding -m32 -c shell/shell.c -o build/shell.o
	$(CC) -ffreestanding -m32 -c interrupt/idt.c -o build/idt.o
	$(CC) -ffreestanding -m32 -c interrupt/pic.c -o build/pic.o
	$(CC) -ffreestanding -m32 -c drivers/timer.c -o build/timer.o
	$(CC) -ffreestanding -m32 -c drivers/keyboard.c -o build/keyboard.o
	$(CC) -ffreestanding -m32 -c memory/heap.c -o build/heap.o
	$(CC) -ffreestanding -m32 -c memory/pmm.c -o build/pmm.o

	i686-elf-ld -m elf_i386 -n -o kernel.bin \
	-T linker.ld \
	build/boot.o build/kernel.o build/shell.o \
	build/idt.o build/isr.o build/pic.o build/timer.o \
	build/keyboard.o build/heap.o build/pmm.o build/stdlib.o

	mkdir -p iso/boot/grub

	cp kernel.bin iso/boot/

	i686-elf-grub-mkrescue -o myos.iso iso

	qemu-system-i386 -cdrom myos.iso