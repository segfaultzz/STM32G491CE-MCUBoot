#ifndef MCUBOOT_CONFIG_H
#define MCUBOOT_CONFIG_H

/*
 * MCUboot configuration for STM32G491CE (bare metal, HAL).
 * Flash layout: bootloader 64 KB, slot 0 200 KB, slot 1 200 KB, scratch 48 KB.
 */

/* ---- Signature: EC P-256 (ECDSA) ------------------------------------- */
#define MCUBOOT_SIGN_EC256

/* ---- Crypto backend: tinycrypt (SHA-256 + ECDSA) -----------------------
 * Exactly one of MBED_TLS / TINYCRYPT / PSA_CRYPTO may be defined.
 * The mbedTLS ASN.1 parser is still used to decode the key and signature. */
#define MCUBOOT_USE_TINYCRYPT

/* ---- Swap strategy ----------------------------------------------------
 * Test/confirm upgrades with rollback. Swap-using-move needs no scratch
 * area; the scratch region in the flash map is simply left unused.
 * Alternative: #define MCUBOOT_OVERWRITE_ONLY (no rollback, simplest). */
#define MCUBOOT_SWAP_USING_MOVE

/* ---- Validation -------------------------------------------------------- */
#define MCUBOOT_VALIDATE_PRIMARY_SLOT
#define MCUBOOT_USE_TLV_ALLOW_LIST 1

/* ---- Flash geometry ---------------------------------------------------- */
/* 200 KB slot / 2 KB page = 100 sectors; keep some headroom. */
#define MCUBOOT_MAX_IMG_SECTORS 128
/* Largest write alignment of the flash (64-bit double word). */
#define MCUBOOT_BOOT_MAX_ALIGN 8
/* Use flash_area_get_sectors() from flash_map_backend.c. */
#define MCUBOOT_USE_FLASH_AREA_GET_SECTORS
/* Single application image. */
#define MCUBOOT_IMAGE_NUMBER 1
/* Flash erases to 0xFF. */
#define MCUBOOT_BOOT_ERASED_VAL 0xFF

/* ---- Serial recovery (SMP over UART) ----------------------------------- */
#define MCUBOOT_SERIAL
/* SMP image commands: image list/state (state-read/state-write) and hash. */
#define MCUBOOT_SERIAL_IMG_GRP_IMAGE_STATE
#define MCUBOOT_SERIAL_IMG_GRP_HASH
/* SMP "os echo" command (handy to check the link). */
#define MCUBOOT_BOOT_MGMT_ECHO
/* Use the bootloader-managed device-with-erase behaviour. */
#define MCUBOOT_DEV_WITH_ERASE
/* No vendor-specific SMP management group. */
#define MCUBOOT_PERUSER_MGMT_GROUP_ENABLED 0

/* ---- Misc -------------------------------------------------------------- */
#define MCUBOOT_HAVE_LOGGING 1
#define MCUBOOT_HAVE_ASSERT_H 1
#define CONFIG_MCUBOOT 1

/* Hook for a watchdog; nothing to do for now. */
#define MCUBOOT_WATCHDOG_FEED() do { } while (0)
#define MCUBOOT_CPU_IDLE()      do { } while (0)

#endif /* MCUBOOT_CONFIG_H */
