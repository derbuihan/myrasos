#include "uart.h"
#include "exception.h"
#include "timer.h"

void kernel_main(void)
{
    uart_init();
    exception_init();
    uart_puts("myrasos booted on qemu virt.\n");
    uart_puts("hello from kernel_main().\n");

    uint64_t count1 = timer_get_count();
    uart_puts("count1=");
    uart_put_hex64(count1);
    uart_puts("\n");

    uint64_t frequency = timer_get_frequency();
    uart_puts("frequency=");
    uart_put_hex64(frequency);
    uart_puts("\n");

    for (int i = 0; i < 100; i++)
    {
    }

    uint64_t count2 = timer_get_count();
    uart_puts("count2=");
    uart_put_hex64(count2);
    uart_puts("\n");

    for (;;)
    {
        __asm__ volatile("wfe");
    }
}
