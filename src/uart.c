#include "uart.h"

#define UART0_BASE 0x09000000UL
#define UART0_DR   ((volatile uint32_t *)(UART0_BASE + 0x00))
#define UART0_FR   ((volatile uint32_t *)(UART0_BASE + 0x18))
#define UART0_IBRD ((volatile uint32_t *)(UART0_BASE + 0x24))
#define UART0_FBRD ((volatile uint32_t *)(UART0_BASE + 0x28))
#define UART0_LCRH ((volatile uint32_t *)(UART0_BASE + 0x2C))
#define UART0_CR   ((volatile uint32_t *)(UART0_BASE + 0x30))
#define UART0_IMSC ((volatile uint32_t *)(UART0_BASE + 0x38))
#define UART0_ICR  ((volatile uint32_t *)(UART0_BASE + 0x44))

static inline void mmio_write(volatile uint32_t* reg, uint32_t value)
{
    *reg = value;
}

static inline uint32_t mmio_read(volatile uint32_t* reg)
{
    return *reg;
}

void uart_init(void)
{
    mmio_write(UART0_CR, 0);
    mmio_write(UART0_ICR, 0x7FF);
    mmio_write(UART0_IBRD, 13);
    mmio_write(UART0_FBRD, 1);
    mmio_write(UART0_LCRH, (3u << 5));
    mmio_write(UART0_IMSC, 0);
    mmio_write(UART0_CR, (1u << 0) | (1u << 8) | (1u << 9));
}

void uart_putc(char c)
{
    while (mmio_read(UART0_FR) & (1u << 5))
    {
    }
    mmio_write(UART0_DR, (uint32_t)c);
}

void uart_puts(const char* s)
{
    while (*s)
    {
        if (*s == '\n')
        {
            uart_putc('\r');
        }
        uart_putc(*s++);
    }
}

void uart_put_hex64(uint64_t value)
{
    static const char digits[] = "0123456789abcdef";
    uart_puts("0x");
    for (int shift = 60; shift >= 0; shift -= 4)
        uart_putc(digits[(value >> shift) & 0xF]);
}
