ENTRY(_start)

SECTIONS
{
    /* QEMU virt RAM starts at 0x40000000. Leave space for the DTB at RAM base. */
    . = 0x40100000;

    .text : ALIGN(8) {
        KEEP(*(.text.boot))
        *(.text*)
    }

    .rodata : ALIGN(8) {
        *(.rodata*)
    }

    .data : ALIGN(8) {
        *(.data*)
    }

    .bss (NOLOAD) : ALIGN(16) {
        __bss_start = .;
        *(.bss*)
        *(COMMON)
        . = ALIGN(16);
        . += 0x4000; /* 16 KiB boot stack */
        _stack_top = .;
        __bss_end = .;
    }

    /DISCARD/ : {
        *(.comment*)
        *(.note*)
        *(.eh_frame*)
    }
}
