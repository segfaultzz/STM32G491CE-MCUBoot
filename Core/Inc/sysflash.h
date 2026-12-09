#ifndef __SYSFLASH_H__
#define __SYSFLASH_H__

#include <stdint.h>

#define FLASH_DEVICE_INTERNAL_FLASH 0

#define FLASH_AREA_BOOTLOADER 0
#define FLASH_AREA_IMAGE_PRIMARY(x) 1
#define FLASH_AREA_IMAGE_SECONDARY(x) 2
#define FLASH_AREA_IMAGE_SCRATCH 3

extern uint32_t __boot_addr, __boot_size;
extern uint32_t __slot0_addr, __slot0_size;
extern uint32_t __slot1_addr, __slot1_size;
extern uint32_t __scratch_addr, __scratch_size;

#endif /* __SYSFLASH_H__ */