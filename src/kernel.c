#include "uart.h"
#include "exception.h"
#include "gic.h"
#include "timer.h"


void kernel_main(void)
{
    uart_init();
    exception_init();
    gic_init();
    timer_init();
    irq_enable();

    uart_puts("myrasos booted on qemu virt.\n");
    uart_puts("hello from kernel_main().\n");

    timer_arm_msec(10000);
    uart_puts("timer armed.\n");

    for (;;)
    {
        __asm__ volatile("wfe");
    }
}
