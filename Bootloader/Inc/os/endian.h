#ifndef SHIM_OS_ENDIAN_H
#define SHIM_OS_ENDIAN_H

/* Shim: SMP headers are big-endian, the Cortex-M4 is little-endian. */
#include <stdint.h>

#ifndef ntohs
#define ntohs(x) ((uint16_t)((((uint16_t)(x) & 0x00FFu) << 8) | \
                             (((uint16_t)(x) & 0xFF00u) >> 8)))
#endif
#ifndef htons
#define htons(x) ntohs(x)
#endif

#endif /* SHIM_OS_ENDIAN_H */
