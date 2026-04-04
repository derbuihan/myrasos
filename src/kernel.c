#include "uart.h"

void kernel_main(void)
{
    uart_init();
    uart_puts("myrasos booted on qemu virt.\n");
    uart_puts("hello from kernel_main().\n");

    for (;;) {
        __asm__ volatile("wfe");
    }
}
