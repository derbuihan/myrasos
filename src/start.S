.section .text.boot
.global _start

_start:
    // Park secondary cores.
    mrs x0, mpidr_el1
    and x0, x0, #0x3
    cbz x0, 1f
0:
    wfe
    b 0b

1:
    // Clear .bss.
    ldr x1, =__bss_start
    ldr x2, =__bss_end
2:
    cmp x1, x2
    b.hs 3f
    str xzr, [x1], #8
    b 2b

3:
    // Setup stack and enter C.
    ldr x0, =_stack_top
    mov sp, x0
    bl kernel_main

4:
    wfe
    b 4b
