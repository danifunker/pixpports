/* wchars.c: C names of wide characters that XP's msvcrt.dll has not */
#include <windows.h>
#include <stdlib.h>
#include <string.h>
wchar_t *wmemchr(const wchar_t *s, wchar_t c, size_t n) { for (; n; n--, s++) if (*s == c) return (wchar_t *)s; return NULL; }
size_t wcrtomb(char *out, wchar_t c, void *state)
{
    char b[8]; int n;
    if (!out) return 1;
    n = wctomb(b, c); if (n < 0) return (size_t)-1;
    memcpy(out, b, n); return n;
}
size_t mbrtowc(wchar_t *out, const char *s, size_t n, void *state)
{
    wchar_t w; int k;
    if (!s) return 0;
    if (!n) return (size_t)-2;
    if (!*s) { if (out) *out = 0; return 0; }
    if (IsDBCSLeadByte((BYTE)*s) && n < 2) return (size_t)-2;
    k = mbtowc(&w, s, n); if (k < 0) return (size_t)-1;
    if (out) *out = w;
    return k;
}

#define IMP(f) void *__imp_##f = (void *)f
IMP(wmemchr); IMP(wcrtomb); IMP(mbrtowc);
