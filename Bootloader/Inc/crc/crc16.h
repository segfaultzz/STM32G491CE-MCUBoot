#ifndef SHIM_CRC16_H
#define SHIM_CRC16_H

/* Shim: CRC16-CCITT (poly 0x1021, MSB first) used by the SMP serial framing. */
#include <stdint.h>
#include <stddef.h>

#define CRC16_INITIAL_CRC 0 /* what to seed crc16 with */

static inline uint16_t crc16_ccitt(uint16_t crc, const void *buf, size_t len)
{
    const uint8_t *p = (const uint8_t *)buf;

    while (len--) {
        crc ^= (uint16_t)((uint16_t)(*p++) << 8);
        for (int i = 0; i < 8; i++) {
            crc = (crc & 0x8000u) ? (uint16_t)((crc << 1) ^ 0x1021u)
                                  : (uint16_t)(crc << 1);
        }
    }
    return crc;
}

#endif /* SHIM_CRC16_H */
