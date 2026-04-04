#include "timer.h"
#include "uart.h"

#define CNTP_CTL_ENABLE (1u << 0)
#define CNTP_CTL_IMASK (1u << 1)

extern void timer_write_tval(uint32_t value);
extern void timer_write_ctl(uint32_t value);

static uint32_t timer_msec_to_ticks(uint64_t msec)
{
    uint64_t frequency = timer_get_frequency();
    uint64_t ticks = msec * frequency / 1000;
    if (ticks == 0) ticks = 1;
    if (ticks > 0xFFFFFFFF) ticks = 0xFFFFFFFF;

    return ticks;
}

void timer_init(void)
{
    timer_write_ctl(CNTP_CTL_IMASK);
}

void timer_arm_msec(uint64_t msec)
{
    uint32_t ticks = timer_msec_to_ticks(msec);
    timer_write_ctl(CNTP_CTL_IMASK);
    timer_write_tval(ticks);
    timer_write_ctl(CNTP_CTL_ENABLE);
}

void timer_handle_irq(void)
{
    timer_write_ctl(CNTP_CTL_IMASK);
    uart_puts("timer irq\n");
}
