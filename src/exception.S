.section .text
.global exception_init
.global irq_enable
.global exception_vectors

.macro VECTOR id
    mov x0, #\id
    b exception_entry
.endm

exception_init:
    adr x0, exception_vectors
    msr vbar_el1, x0
    isb
    ret

irq_enable:
    msr daifclr, #2
    ret

.balign 2048
exception_vectors:
    .balign 128
    VECTOR 0
    .balign 128
    VECTOR 1
    .balign 128
    VECTOR 2
    .balign 128
    VECTOR 3

    .balign 128
    VECTOR 4
    .balign 128
    VECTOR 5
    .balign 128
    VECTOR 6
    .balign 128
    VECTOR 7

    .balign 128
    VECTOR 8
    .balign 128
    VECTOR 9
    .balign 128
    VECTOR 10
    .balign 128
    VECTOR 11

    .balign 128
    VECTOR 12
    .balign 128
    VECTOR 13
    .balign 128
    VECTOR 14
    .balign 128
    VECTOR 15

.balign 128
exception_entry:
    mrs x1, esr_el1
    mrs x2, elr_el1
    mrs x3, far_el1
    mrs x4, spsr_el1
    bl exception_handle

1:
    wfe
    b 1b
