#include "gic.h"

#include "mmio.h"

#define GICD_BASE 0x08000000UL
#define GICC_BASE 0x08010000UL
#define GICD_CTLR ((volatile uint32_t *)(GICD_BASE + 0x00))
#define GICD_IGROUPR0 ((volatile uint32_t *)(GICD_BASE + 0x80))
#define GICD_ISENABLER0 ((volatile uint32_t *)(GICD_BASE + 0x100))
#define GICC_CTLR ((volatile uint32_t *)(GICC_BASE + 0x00))
#define GICC_PMR ((volatile uint32_t *)(GICC_BASE + 0x04))
#define GICC_IAR ((volatile uint32_t *)(GICC_BASE + 0x0c))
#define GICC_EOIR ((volatile uint32_t *)(GICC_BASE + 0x10))

static void gic_set_group0(uint32_t intid)
{
    uint32_t value = mmio_read(GICD_IGROUPR0);
    value &= ~(1u << intid);
    mmio_write(GICD_IGROUPR0, value);
}


void gic_enable_ppi(uint32_t intid)
{
    mmio_write(GICD_ISENABLER0, 1u << intid);
}

void gic_init(void)
{
    mmio_write(GICD_CTLR, 0);
    mmio_write(GICC_CTLR, 0);

    gic_set_group0(GIC_INTID_EL1_PHYS_TIMER);
    gic_enable_ppi(GIC_INTID_EL1_PHYS_TIMER);

    mmio_write(GICC_PMR, 0xff);

    mmio_write(GICD_CTLR, 1u);
    mmio_write(GICC_CTLR, 1u);
}

uint32_t gic_ack_irq(void)
{
    return mmio_read(GICC_IAR);
}

uint32_t gic_irq_id(uint32_t iar)
{
    return iar & 0x3ffu;
}

void gic_end_irq(uint32_t iar)
{
    mmio_write(GICC_EOIR, iar);
}
