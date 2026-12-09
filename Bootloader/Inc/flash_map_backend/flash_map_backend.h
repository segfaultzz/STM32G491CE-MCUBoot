#ifndef __FLASH_MAP_BACKEND_H__
#define __FLASH_MAP_BACKEND_H__

#include <stdint.h>

/* Describes one flash region (slot 0, slot 1, scratch, ...). */
struct flash_area {
    uint8_t  fa_id;         /* slot/scratch identification */
    uint8_t  fa_device_id;  /* device id (only one internal flash here) */
    uint16_t pad16;
    uint32_t fa_off;        /* absolute flash address of the area */
    uint32_t fa_size;       /* size of the area in bytes */
};

/* Describes one erasable sector inside a flash area. */
struct flash_sector {
    uint32_t fs_off;        /* offset from the start of its flash area */
    uint32_t fs_size;       /* sector size in bytes */
};

static inline uint8_t  flash_area_get_id(const struct flash_area *fa)        { return fa->fa_id; }
static inline uint8_t  flash_area_get_device_id(const struct flash_area *fa) { return fa->fa_device_id; }
static inline uint32_t flash_area_get_off(const struct flash_area *fa)       { return fa->fa_off; }
static inline uint32_t flash_area_get_size(const struct flash_area *fa)      { return fa->fa_size; }
static inline uint32_t flash_sector_get_off(const struct flash_sector *fs)   { return fs->fs_off; }
static inline uint32_t flash_sector_get_size(const struct flash_sector *fs)  { return fs->fs_size; }

int  flash_area_open(uint8_t id, const struct flash_area **area_outp);
void flash_area_close(const struct flash_area *fa);
int  flash_area_read(const struct flash_area *fa, uint32_t off, void *dst, uint32_t len);
int  flash_area_write(const struct flash_area *fa, uint32_t off, const void *src, uint32_t len);
int  flash_area_erase(const struct flash_area *fa, uint32_t off, uint32_t len);
uint32_t flash_area_align(const struct flash_area *area);
uint8_t  flash_area_erased_val(const struct flash_area *area);
int  flash_area_get_sectors(int fa_id, uint32_t *count, struct flash_sector *sectors);
int  flash_area_get_sector(const struct flash_area *area, uint32_t off, struct flash_sector *sector);
int  flash_area_id_from_multi_image_slot(int image_index, int slot);
int  flash_area_id_from_image_slot(int slot);

#endif /* __FLASH_MAP_BACKEND_H__ */
