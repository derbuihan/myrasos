#ifndef MYRASOS_TIMER_H
#define MYRASOS_TIMER_H

#include <stdint.h>

uint64_t timer_get_frequency(void);
uint64_t timer_get_count(void);

void timer_init(void);
void timer_arm_msec(uint64_t msec);
void timer_handle_irq(void);

#endif //MYRASOS_TIMER_H
