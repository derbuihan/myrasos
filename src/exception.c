#include "exception.h"

#include "gic.h"
#include "timer.h"
#include "uart.h"

#define VECTOR_CURRENT_EL_SPX_IRQ 5

static const char* exception_vector_name(uint64_t vector_id)
{
    static const char* names[16] = {
        "current_el_sp0_sync",
        "current_el_sp0_irq",
        "current_el_sp0_fiq",
        "current_el_sp0_serror",
        "current_el_spx_sync",
        "current_el_spx_irq",
        "current_el_spx_fiq",
        "current_el_spx_serror",
        "lower_el_aarch64_sync",
        "lower_el_aarch64_irq",
        "lower_el_aarch64_fiq",
        "lower_el_aarch64_serror",
        "lower_el_aarch32_sync",
        "lower_el_aarch32_irq",
        "lower_el_aarch32_fiq",
        "lower_el_aarch32_serror",
    };
    if (vector_id < 16) return names[vector_id];
    return "unknown";
}

static void exception_handle_dump(uint64_t vector_id,
                                  uint64_t esr,
                                  uint64_t elr,
                                  uint64_t far,
                                  uint64_t spsr
)
{
    uart_puts("exception: ");
    uart_puts(exception_vector_name(vector_id));
    uart_puts("\n");

    uart_puts("esr=");
    uart_put_hex64(esr);
    uart_puts("\n");

    uart_puts("elr=");
    uart_put_hex64(elr);
    uart_puts("\n");

    uart_puts("far=");
    uart_put_hex64(far);
    uart_puts("\n");

    uart_puts("spsr=");
    uart_put_hex64(spsr);
    uart_puts("\n");

    uart_puts("halted in exception handler\n");
}

static void exception_handle_irq()
{
    uint32_t iar = gic_ack_irq();
    uint32_t intid = gic_irq_id(iar);

    uart_puts("exception: current_el_spx_irq\n");

    if (intid == GIC_INTID_EL1_PHYS_TIMER)
    {
        timer_handle_irq();
    }
    else
    {
        uart_puts("unexpected irq intid=");
        uart_put_hex64(intid);
        uart_puts("\n");
    }

    gic_end_irq(iar);
}

void exception_handle(uint64_t vector_id,
                      uint64_t esr,
                      uint64_t elr,
                      uint64_t far,
                      uint64_t spsr
)
{
    if (vector_id == VECTOR_CURRENT_EL_SPX_IRQ)
    {
        exception_handle_irq();
        return;
    }

    exception_handle_dump(vector_id, esr, elr, far, spsr);
    uart_puts("halted in exception handler\n");
}
