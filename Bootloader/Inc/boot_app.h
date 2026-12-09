#ifndef BOOT_APP_H
#define BOOT_APP_H

/*
 * Bootloader entry point. Call it from main() after the clock, GPIO and
 * USART2 have been initialised. It only returns if booting fails in a way
 * that cannot be recovered (normally it jumps to the app or stays in serial
 * recovery).
 */
void bootloader_run(void);

#endif /* BOOT_APP_H */
