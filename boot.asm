section .multiboot
align 4
    dd 0x1BADB002
    dd 0
    dd -(0x1BADB002)

section .bss
align 16
stack_bottom:
    resb 16384 ; 16 KB stack
stack_top:

section .text
global start
extern kernel_main

start:
    mov esp, stack_top   ; Initialize the stack pointer
    call kernel_main

hang:
    jmp hang