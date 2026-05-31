global isr0
global isr32
global isr33
global idt_load

extern divide_by_zero_handler
extern irq0_handler
extern irq1_handler

isr0:
    cli
    call divide_by_zero_handler
hang:
    hlt
    jmp hang
idt_load:
    mov eax, [esp + 4]
    lidt [eax]
    ret
isr32:
    cli
    pushad
    call irq0_handler
    popad

    mov al,0x20
    out 0x20, al
    sti
    iret

isr33:
    cli
    pushad
    call irq1_handler
    popad

    mov al,0x20
    out 0x20, al
    sti
    iret
