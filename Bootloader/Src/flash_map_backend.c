#include "flash_map_backend/flash_map_backend.h"
#include "stm32g491xx.h"
#include "stm32g4xx_hal.h"
#include "stm32g4xx_hal_flash.h"
#include "sysflash/sysflash.h"
#include <stddef.h>
#include <stdint.h>
#include <string.h>

static struct flash_area g_flash_areas[] = {
    {
        .fa_id = FLASH_AREA_BOOTLOADER,
        .fa_device_id = FLASH_DEVICE_INTERNAL_FLASH,
        .fa_off = 0x00000000,  /*Offset from base addr 0x08000000*/
        .fa_size = 0x00010000, /*64KB Size for Bootloader*/
    },
    {
        .fa_id = FLASH_AREA_IMAGE_PRIMARY(0),
        .fa_device_id = FLASH_DEVICE_INTERNAL_FLASH,
        .fa_off = 0x00010000,  /*Offset from base addr 0x08000000 (slot 0 =
                                  0x08010000)*/
        .fa_size = 0x00032000, /*200KB Size for primary slot (slot 0)*/
    },
    {
        .fa_id = FLASH_AREA_IMAGE_SECONDARY(0),
        .fa_device_id = FLASH_DEVICE_INTERNAL_FLASH,
        .fa_off = 0x00042000,  /*Offset from base addr 0x08000000 (slot 1 =
                                  0x08042000)*/
        .fa_size = 0x00032000, /*200KB Size for secondary slot (slot 1)*/
    },
    {
        .fa_id = FLASH_AREA_IMAGE_SCRATCH,
        .fa_device_id = FLASH_DEVICE_INTERNAL_FLASH,
        .fa_off = 0x00074000,  /*Offset from base addr 0x08000000 (scratch =
                                  0x08074000)*/
        .fa_size = 0x0000C000, /*48KB Size for scratch area*/
    }};

/*
 * Look up a flash area by its ID (bootloader, slot 0, slot 1, scratch) and
 * hand back a pointer to its entry in g_flash_areas[].
 * MCUboot calls this before every access to a slot.
 * Returns 0 on success, -1 if the ID is not in the table.
 */
int flash_area_open(uint8_t id, const struct flash_area **fa) {
  for (size_t i = 0; i < sizeof(g_flash_areas) / sizeof(g_flash_areas[0]);
       i++) {
    if (g_flash_areas[i].fa_id == id) {
      *fa = &g_flash_areas[i];
      return 0;
    }
  }
  return -1;
}

/*
 * Counterpart of flash_area_open(). Areas are static table entries, so there
 * is nothing to release.
 */
void flash_area_close(const struct flash_area *fa) { (void)fa; }

/*
 * Minimum write alignment/size in bytes. The G4 flash is programmed in 64-bit
 * double words, so MCUboot must align its writes (and the image trailer
 * fields) to 8 bytes.
 */
uint32_t flash_area_align(const struct flash_area *fa) {
  (void)fa;
  return 8u;
}

/*
 * Value a byte reads back after an erase. STM32 flash erases to 0xFF.
 * MCUboot uses this to detect unwritten trailer fields.
 */
uint8_t flash_area_erased_val(const struct flash_area *fa) {
  (void)fa;
  return 0xFFU;
}

/*
 * Read len bytes from offset off inside the area into dst.
 * Internal flash is memory-mapped, so a memcpy from FLASH_BASE (0x08000000)
 * plus the area offset is enough; no HAL call is needed.
 * Returns 0 on success, -1 if the range falls outside the area.
 */
int flash_area_read(const struct flash_area *fa, uint32_t off, void *dst,
                    uint32_t len) {
  if ((off + len) > fa->fa_size)
    return -1;
  memcpy(dst, (void *)(FLASH_BASE + fa->fa_off + off), len);
  return 0;
}

/*
 * Write len bytes from src to offset off inside the area.
 * Flash can only be programmed in 64-bit double words, so both the offset and
 * the length must be multiples of 8, and the target must already be erased.
 * The flash is unlocked only for the duration of the write, and stale error
 * flags are cleared first so an old error doesn't fail this operation.
 * Returns 0 on success, -1 on a bad range/alignment or a programming error.
 */
int flash_area_write(const struct flash_area *fa, uint32_t off, const void *src,
                     uint32_t len) {
  /* Reject out-of-range or unaligned requests */
  if (((off + len) > fa->fa_size) || (off % 8) != 0 || (len % 8) != 0) {
    return -1;
  }

  HAL_FLASH_Unlock();
  __HAL_FLASH_CLEAR_FLAG(FLASH_FLAG_ALL_ERRORS);

  const uint8_t *src_bytes = (const uint8_t *)src;
  uint32_t addr = FLASH_BASE + fa->fa_off + off; /* absolute address */

  /* Program 8 bytes at a time */
  for (uint32_t i = 0; i < len; i += 8) {
    uint64_t dword;
    /* memcpy avoids an unaligned 64-bit read from src */
    memcpy(&dword, &src_bytes[i], sizeof(uint64_t));
    if (HAL_FLASH_Program(FLASH_TYPEPROGRAM_DOUBLEWORD, addr + i, dword) !=
        HAL_OK) {
      HAL_FLASH_Lock(); /* always re-lock, even on failure */
      return -1;
    }
  }

  HAL_FLASH_Lock();
  return 0;
}

/*
 * Erase len bytes starting at offset off inside the area.
 * The G4 erases whole pages (FLASH_PAGE_SIZE), so off and len must be page
 * aligned. The absolute page number is (area offset + off) / page size.
 * Returns 0 on success, -1 on a bad range/alignment or an erase error.
 */
int flash_area_erase(const struct flash_area *fa, uint32_t off, uint32_t len) {
  /* Reject out-of-range or non-page-aligned requests */
  if ((off + len) > fa->fa_size || (off % FLASH_PAGE_SIZE) != 0 ||
      (len % FLASH_PAGE_SIZE) != 0) {
    return -1;
  }

  FLASH_EraseInitTypeDef erase_init = {
      .TypeErase = FLASH_TYPEERASE_PAGES,
      .Banks = FLASH_BANK_1,
      .Page = (fa->fa_off + off) / FLASH_PAGE_SIZE, /* first page to erase */
      .NbPages = len / FLASH_PAGE_SIZE,             /* number of pages */
  };

  uint32_t page_error = 0; /* receives the first failing page, if any */
  HAL_FLASH_Unlock();
  __HAL_FLASH_CLEAR_FLAG(FLASH_FLAG_ALL_ERRORS);
  HAL_StatusTypeDef status = HAL_FLASHEx_Erase(&erase_init, &page_error);
  HAL_FLASH_Lock();

  return (status == HAL_OK) ? 0 : -1;
}

/*
 * Describe the erase sectors of an area. MCUboot uses this to know the layout
 * for swapping. Every sector here is one flash page.
 * On entry *count is the capacity of the sectors[] array; on return it holds
 * the number of sectors filled in. fs_off is relative to the area start.
 * Returns 0 on success, -1 if the ID is unknown or the array is too small.
 */
int flash_area_get_sectors(int fa_id, uint32_t *count,
                           struct flash_sector *sectors) {
  const struct flash_area *fa;
  if (flash_area_open(fa_id, &fa) != 0)
    return -1;

  uint32_t num_pages = fa->fa_size / FLASH_PAGE_SIZE;
  if (*count < num_pages) /* caller's array can't hold them all */
    return -1;

  for (uint32_t i = 0; i < num_pages; i++) {
    sectors[i].fs_off = i * FLASH_PAGE_SIZE;
    sectors[i].fs_size = FLASH_PAGE_SIZE;
  }
  *count = num_pages;
  return 0;
}

/*
 * Find the sector (flash page) that contains offset off inside the area.
 * fs_off is relative to the area start. Returns 0, or -1 if off is outside.
 */
int flash_area_get_sector(const struct flash_area *area, uint32_t off,
                          struct flash_sector *sector) {
  if (off >= area->fa_size)
    return -1;

  sector->fs_off = (off / FLASH_PAGE_SIZE) * FLASH_PAGE_SIZE;
  sector->fs_size = FLASH_PAGE_SIZE;
  return 0;
}

/*
 * Map an image index and slot number to a flash area ID.
 * slot 0 = primary (the image that runs), slot 1 = secondary (the upload/
 * update slot). Only a single image (image_index 0) is supported here.
 * Returns the area ID, or -1 for an unsupported image index or slot.
 */
int flash_area_id_from_multi_image_slot(int image_index, int slot) {
  if (image_index != 0)
    return -1;

  switch (slot) {
  case 0:
    return FLASH_AREA_IMAGE_PRIMARY(0);
  case 1:
    return FLASH_AREA_IMAGE_SECONDARY(0);
  default:
    return -1;
  }
}

/* Single-image shorthand: same as image index 0. */
int flash_area_id_from_image_slot(int slot) {
  return flash_area_id_from_multi_image_slot(0, slot);
}