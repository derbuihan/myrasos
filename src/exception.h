#ifndef MYRASOS_EXCEPTION_H
#define MYRASOS_EXCEPTION_H

#include <stdint.h>

void exception_init(void);
void irq_enable(void);
void exception_handle(uint64_t vector_id,
                      uint64_t esr,
                      uint64_t elr,
                      uint64_t far,
                      uint64_t spsr
);

#endif //MYRASOS_EXCEPTION_H
