#ifndef SHIM_OS_CPUTIME_H
#define SHIM_OS_CPUTIME_H

/* Shim: boot_serial.c waits 250 ms before resetting after "os reset". */
#include <stdint.h>
#include "stm32g4xx_hal.h"

static inline void os_cputime_delay_usecs(uint32_t usecs)
{
    HAL_Delay((usecs + 999u) / 1000u);
}

#endif /* SHIM_OS_CPUTIME_H */
