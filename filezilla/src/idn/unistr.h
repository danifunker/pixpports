/* unistr.h: u8_check, the first place that is no UTF-8, or 0 */
#pragma once
#include <stddef.h>
#include <stdint.h>
static __inline const uint8_t *u8_check(const uint8_t *s, size_t n)
{
    while (n) {
        unsigned c = *s, v, k, i;
        if (c < 0x80) { s++; n--; continue; }
        if (c >= 0xC2 && c < 0xE0) { k = 1; v = c & 31; }
        else if (c >= 0xE0 && c < 0xF0) { k = 2; v = c & 15; }
        else if (c >= 0xF0 && c < 0xF5) { k = 3; v = c & 7; }
        else return s;
        if (n <= k) return s;
        for (i = 1; i <= k; i++) { if ((s[i] & 0xC0) != 0x80) return s; v = v << 6 | (s[i] & 63); }
        if ((k == 2 && v < 0x800) || (k == 3 && (v < 0x10000 || v > 0x10FFFF)) || (v >= 0xD800 && v < 0xE000)) return s;
        s += k + 1; n -= k + 1;
    }
    return NULL;
}
