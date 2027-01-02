/* c-strcase.h: upper and lower case of ASCII alone */
#pragma once
#include <stddef.h>
static __inline int c_strncasecmp(const char *a, const char *b, size_t n)
{
    for (; n; n--, a++, b++) {
        int x = (unsigned char)*a, y = (unsigned char)*b;
        if (x >= 'A' && x <= 'Z') x += 32;
        if (y >= 'A' && y <= 'Z') y += 32;
        if (x != y || !x) return x - y;
    }
    return 0;
}
#define c_strcasecmp(a, b) c_strncasecmp(a, b, (size_t)-1)
