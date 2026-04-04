#ifndef MYRASOS_MMIO_H
#define MYRASOS_MMIO_H

#include <stdint.h>


static inline void mmio_write(volatile uint32_t* addr, uint32_t value)
{
    *addr = value;
}

static inline uint32_t mmio_read(volatile uint32_t* reg)
{
    return *reg;
}


#endif //MYRASOS_MMIO_H
