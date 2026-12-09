#ifndef SHIM_OS_H
#define SHIM_OS_H

/* Shim for boot_serial.c (its fallback branch expects Mynewt's os/os.h). */
#include <stdint.h>
#include <stddef.h>

#ifndef MIN
#define MIN(a, b) (((a) < (b)) ? (a) : (b))
#endif
#ifndef MAX
#define MAX(a, b) (((a) > (b)) ? (a) : (b))
#endif

#endif /* SHIM_OS_H */
