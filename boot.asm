section .multiboot
align 4
    dd 0x1BADB002
    dd 3
    dd -(0x1BADB002 + 3)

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
    push ebx             ; Pass the Multiboot information pointer
    push eax             ; Pass the Multiboot magic value
    call kernel_main

hang:
    jmp hang