bits 32

global serial_isr
extern serial_interrupt

section .text

serial_isr:
    cli


    pushad

    push ds
    push es
    push fs
    push gs

    cld

    call serial_interrupt

    pop gs
    pop fs
    pop es
    pop ds

    popad

    iret

