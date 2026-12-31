#include "rows.h"

uint32_t rows_add_title_id(uint8_t *dst, const uint8_t *src, uint32_t n)
{
    if (!src || n == 0 || n >= ROWS_MAX)
        return 0;

    uint32_t at = n;
    for (uint32_t i = 0; i < n; i++) {
        if (src[i] > 10)
            return 0;
        if (src[i] == ROW_NAME && at == n)
            at = i + 1;
    }

    uint32_t out = 0;
    for (uint32_t i = 0; i <= n; i++) {
        if (i == at)
            dst[out++] = ROW_TITLE_ID;
        if (i < n)
            dst[out++] = src[i];
    }
    return out;
}

uint32_t stub_target(const uint32_t *stub)
{
    if ((stub[0] & 0xFFF0F000u) != 0xE300C000u ||   /* movw ip, #lo */
        (stub[1] & 0xFFF0F000u) != 0xE340C000u ||   /* movt ip, #hi */
        stub[2] != 0xE12FFF1Cu)                     /* bx ip */
        return 0;
    uint32_t lo = ((stub[0] >> 4) & 0xF000u) | (stub[0] & 0xFFFu);
    uint32_t hi = ((stub[1] >> 4) & 0xF000u) | (stub[1] & 0xFFFu);
    return (hi << 16) | lo;
}

uint32_t title_id_to_utf16(uint16_t *dst, uint32_t cap, const char *src)
{
    uint32_t n = 0;
    if (src)
        for (; src[n]; n++) {
            if (n + 1 >= cap || src[n] < 0x21 || src[n] > 0x7E) {
                n = 0;
                break;
            }
            dst[n] = (uint16_t)src[n];
        }
    dst[n] = 0;
    return n;
}
