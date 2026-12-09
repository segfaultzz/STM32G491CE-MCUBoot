#ifndef SHIM_BASE64_H
#define SHIM_BASE64_H

/* Shim: Mynewt-style base64 API expected by boot_serial.c. */
#include <stdint.h>

/* Size of the encoded text for n input bytes (incl. terminating NUL). */
#define BASE64_ENCODE_SIZE(n) ((((n) + 2) / 3) * 4 + 1)

/* Encode len bytes; optionally NUL-terminate. Returns the encoded length. */
int base64_encode(const void *src, int len, char *dst, int terminate);
/* Decode a NUL-terminated string. Returns decoded length or -1 on error. */
int base64_decode(const char *src, void *dst);
/* Upper bound on the decoded size of a NUL-terminated string. */
int base64_decode_len(const char *src);

#endif /* SHIM_BASE64_H */
