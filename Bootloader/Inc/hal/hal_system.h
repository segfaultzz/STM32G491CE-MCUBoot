#ifndef SHIM_HAL_SYSTEM_H
#define SHIM_HAL_SYSTEM_H

/* Shim: called by boot_serial.c for "os reset". */
#include "stm32g4xx_hal.h"

static inline void hal_system_reset(void)
{
    NVIC_SystemReset();
}

#endif /* SHIM_HAL_SYSTEM_H */
