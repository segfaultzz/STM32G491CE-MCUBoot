/* Small base64 codec for the SMP serial framing (see Inc/base64/base64.h). */
#include "base64/base64.h"

static const char b64_enc[] =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

static int b64_val(char c)
{
    if (c >= 'A' && c <= 'Z') return c - 'A';
    if (c >= 'a' && c <= 'z') return c - 'a' + 26;
    if (c >= '0' && c <= '9') return c - '0' + 52;
    if (c == '+') return 62;
    if (c == '/') return 63;
    return -1;
}

int base64_encode(const void *src, int len, char *dst, int terminate)
{
    const uint8_t *s = (const uint8_t *)src;
    int o = 0;

    for (int i = 0; i < len; i += 3) {
        uint32_t v = (uint32_t)s[i] << 16;
        if (i + 1 < len) v |= (uint32_t)s[i + 1] << 8;
        if (i + 2 < len) v |= s[i + 2];

        dst[o++] = b64_enc[(v >> 18) & 0x3F];
        dst[o++] = b64_enc[(v >> 12) & 0x3F];
        dst[o++] = (i + 1 < len) ? b64_enc[(v >> 6) & 0x3F] : '=';
        dst[o++] = (i + 2 < len) ? b64_enc[v & 0x3F] : '=';
    }
    if (terminate) {
        dst[o] = '\0';
    }
    return o;
}

int base64_decode_len(const char *src)
{
    int n = 0;
    while (src[n] != '\0' && src[n] != '\n' && src[n] != '\r') n++;
    return (n / 4) * 3 + 3;
}

int base64_decode(const char *src, void *dst)
{
    uint8_t *d = (uint8_t *)dst;
    int o = 0;
    uint32_t acc = 0;
    int bits = 0;

    /* The input line ends in CR/LF rather than NUL; stop at any of them. */
    for (; *src != '\0' && *src != '=' && *src != '\n' && *src != '\r'; src++) {
        int v = b64_val(*src);
        if (v < 0) {
            return -1;
        }
        acc = (acc << 6) | (uint32_t)v;
        bits += 6;
        if (bits >= 8) {
            bits -= 8;
            d[o++] = (uint8_t)(acc >> bits);
        }
    }
    return o;
}
