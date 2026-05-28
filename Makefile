CC=i686-elf-gcc
all:
	nasm -f elf32 boot.asm -o boot.o
	nasm -f elf32 isr.asm -o isr.o

	$(CC) -ffreestanding -m32 -c kernel.c -o kernel.o
	$(CC) -ffreestanding -m32 -c idt.c -o idt.o
	
	i686-elf-ld -m elf_i386 -n -o kernel.bin \
	-T linker.ld \
	boot.o kernel.o idt.o isr.o 

	mkdir -p iso/boot/grub

	cp kernel.bin iso/boot/
	cp grub.cfg iso/boot/grub/

	i686-elf-grub-mkrescue -o myos.iso iso

	qemu-system-i386 -cdrom myos.iso