#include "uart.h"
#include "exception.h"

void kernel_main(void)
{
    uart_init();
    exception_init();
    uart_puts("myrasos booted on qemu virt.\n");
    uart_puts("hello from kernel_main().\n");

    __asm__ volatile("brk 0");

    for (;;)
    {
        __asm__ volatile("wfe");
    }
}
