global isr0
global idt_load
extern divide_by_zero_handler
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

