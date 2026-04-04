#ifndef MYRASOS_GIC_H
#define MYRASOS_GIC_H

#include <stdint.h>

#define GIC_INTID_EL1_PHYS_TIMER 30

void gic_enable_ppi(uint32_t intid);
void gic_init(void);

uint32_t gic_ack_irq(void);
uint32_t gic_irq_id(uint32_t iar);
void gic_end_irq(uint32_t iar);

#endif //MYRASOS_GIC_H
