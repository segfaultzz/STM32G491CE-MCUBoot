# STM32G491CE MCUboot Bootloader

Bare-metal (STM32 HAL + CMake) MCUboot bootloader with **serial recovery over SMP**.
Upload signed firmware from a PC with [smpmgr](https://github.com/intercreate/smpmgr) over USART2.
An example app (`Examples/BlinkApp`) is included.

**Tested on hardware:** `os echo`, `image state-read`, `image upload`, boot of the signed
BlinkApp (LED toggles, `VTOR` = `0x08010200`). **Not tested yet:** the slot 1 to slot 0 swap
and rollback.

## Memory map

| Region     | Address      | Size     |
|------------|--------------|----------|
| Bootloader | `0x08000000` | 64 KB    |
| Slot 0     | `0x08010000` | 200 KB (`0x32000`) |
| Slot 1     | `0x08042000` | 200 KB (`0x32000`) |
| Scratch    | `0x08074000` | 48 KB (unused by swap-using-move) |

Keep these equal in `STM32G491xx_FLASH.ld`, `Bootloader/Src/flash_map_backend.c` and the
`--slot-size` given to imgtool. Pins: USART2 on PA2/PA3, recovery button PB2 (active low),
LED PC13.

## Layout

```
CMakeLists.txt, STM32G491xx_FLASH.ld, Core/        CubeMX project (main.c calls bootloader_run())
Bootloader/Src/   boot_app.c  flash_map_backend.c  key_table.c  base64.c
Bootloader/Inc/   boot_app.h  flash_map_backend/  sysflash/  mcuboot_config/
                  os/ crc/ base64/ hal/ bsp/       (shims for boot_serial.c)
Bootloader/keys/  signing-ec256.pem                PRIVATE key, git-ignored
Examples/BlinkApp/                                 example app
ThirdParty/mcuboot/                                MCUboot sources
```

Header folder names (`sysflash/`, `flash_map_backend/`, `mcuboot_config/`) must stay as they
are: MCUboot includes them by those paths.

## Boot flow

1. Reset, then `main()` initialises clock, GPIO, USART2 and calls `bootloader_run()`.
2. PB2 held low: serial recovery.
3. Otherwise `boot_go()` validates, swaps if pending, picks the image, and `do_boot()` jumps to it.
4. No valid image: serial recovery.

## Step by step: build and flash the bootloader

Needs: Arm GNU toolchain, CMake, Ninja, OpenOCD, `imgtool` (`pip install imgtool`), smpmgr.

1. **Create a signing key** (a fresh clone has none; skip if you already have one):
   ```
   imgtool keygen -k Bootloader/keys/signing-ec256.pem -t ecdsa-p256
   imgtool getpub -k Bootloader/keys/signing-ec256.pem -e lang-c
   ```
   Paste the printed `ecdsa_pub_key[]` and `ecdsa_pub_key_len` over the ones in
   `Bootloader/Src/key_table.c`. The private key and `key_table.c` must always match.
2. **Build** (use Release for real use; Debug is slow at signature checks):
   ```
   cmake --preset Debug
   cmake --build build/Debug
   ```
3. **Flash:**
   ```
   openocd -f interface/stlink.cfg -f target/stm32g4x.cfg -c "program build/Debug/STM32G491CE-MCUBoot.elf verify reset exit"
   ```
4. **Check the link:** hold PB2, press reset, then
   `smpmgr --port COM4 os echo hello` (replace `COM4`). Expect `hello`.
   A warning about MCUmgr parameters (`ENOTSUP`) is normal.

## Step by step: run the example app

1. **Build and sign** (uses the key above):
   ```
   cd Examples/BlinkApp
   cmake --preset Release
   cmake --build build/Release
   ```
   Outputs in `build/Release/`: `BlinkApp-signed.bin` (for smpmgr) and
   `BlinkApp-signed-confirmed.bin` (for flashing straight into slot 0).
2. **Enter recovery:** hold PB2 and press reset.
3. **Upload:** `smpmgr --port COM4 --timeout 30 image upload build/Release/BlinkApp-signed.bin`
4. **Check:** `smpmgr --port COM4 image state-read` shows the image and its hash.
5. **Run:** `smpmgr --port COM4 os reset`. The LED on PC13 toggles every 500 ms.
6. **Optional, flash slot 0 directly:**
   `openocd ... -c "program build/Release/BlinkApp-signed-confirmed.bin 0x08010000 verify reset exit"`

smpmgr commands: `image upload [--slot N] file`, `image state-read`,
`image state-write <hash> [--confirm]`, `os echo`, `os reset`, global `--timeout N`.

To try an update (untested): build a second version (`cmake -DVERSION=2.0.0 ...`), upload it
with `--slot 1`, run `image state-write <hash>` (test swap) or add `--confirm` (permanent),
then `os reset`. An unconfirmed image is reverted at the next reset unless the app calls
`boot_set_confirmed()`.

## Writing your own app

1. Linker: `FLASH ORIGIN = 0x08010200`, `LENGTH = 0x31E00` (slot 0 + 0x200 header).
2. Set `SCB->VTOR = 0x08010200` at the start of `main()` (must be 0x200-aligned).
3. Do not reconfigure the PLL: the bootloader leaves it running. Call `SystemCoreClockUpdate()`
   before `HAL_Init()`.
4. `objcopy -O binary app.elf app.bin`, then
   ```
   imgtool sign --key Bootloader/keys/signing-ec256.pem --header-size 0x200 --align 8 \
                --slot-size 0x32000 --version 1.0.0 --pad-header app.bin signed.bin
   ```
   Add `--confirm` if you write the image directly into slot 0.

`Examples/BlinkApp` does all of this; copy it.

## Configuration (`Bootloader/Inc/mcuboot_config/mcuboot_config.h`)

EC P-256 signatures, tinycrypt, `MCUBOOT_SWAP_USING_MOVE`, primary-slot validation, 128 max
sectors, 8-byte alignment, serial recovery with image state, hash and `os echo`.
Logging is off. For the simplest mode (no rollback) use `MCUBOOT_OVERWRITE_ONLY`.

## What was written for this port

- `flash_map_backend.c`: MCUboot flash API on the HAL (8-byte writes, 2 KB page erase).
- `boot_app.c`: entry logic, UART transport, jump to the app.
- `key_table.c`: public key table. `base64.c` and the shim headers: what `boot_serial.c`
  needs on bare metal (it only supports Zephyr, ESP and Mynewt).
- `main.c`: two lines in USER CODE sections.
- Sources taken from `ThirdParty/mcuboot` (see `CMakeLists.txt`): bootutil, boot_serial,
  zcbor, tinycrypt, mbedTLS ASN.1.

## Problems met and fixes

| Symptom | Fix |
|---------|-----|
| `incomplete element type 'struct flash_area'` | Define the struct in `flash_map_backend.h`. |
| `implicit declaration of 'ASSERT'` | `#define ASSERT assert` in `mcuboot_assert.h`. |
| `flash_area_get_sector` missing | Added to the backend. |
| `MCUBOOT_PERUSER_MGMT_GROUP_ENABLED` undeclared | Defined as 0. |
| undefined `boot_read_image_headers`, `boot_state_init` | Add `bootutil_loader.c` to CMake. |
| `memory region SCRATCH not declared` | Typo `SCRACTH` in the linker script. |
| `os echo` times out | Define `MCUBOOT_BOOT_MGMT_ECHO`. |
| No reply to any request | `base64_decode()` must stop at the trailing newline. |
| `HAL_Delay` hangs in the app | `PRIMASK` was set after the jump; `do_boot()` calls `__enable_irq()`. |
| smpmgr timeouts | Debug builds verify signatures slowly: `--timeout 30` or build Release. |
| `imgtool getpub -e c` fails | Use `-e lang-c`; imgtool 2.5.2 emits only the key bytes. |
| smpmgr `upload` not found | The command is `image upload`; state is `image state-read`. |

## Notes

- The G491 is single-bank with 2 KB pages. Flash writes must be 8-byte aligned.
- Keep `Bootloader/keys/signing-ec256.pem` secret and backed up. Without it you cannot sign
  images for this bootloader.
- The Debug bootloader uses about 86% of its 64 KB region; build Release before adding features.
- `flash_area_write/erase` unlock and lock the flash on every call (correct, a bit slow).
- `ThirdParty/mcuboot` is its own git repository. Before pushing this project, remove its
  `.git` folder (or add it as a submodule), otherwise GitHub will not contain its files.

## References

- https://docs.mcuboot.com, https://github.com/mcu-tools/mcuboot
- https://github.com/intercreate/smpmgr
- RM0440 (STM32G4 reference manual), flash chapter
