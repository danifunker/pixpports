/* xpvlc.c: functions of C99 that msvcrt.dll has not */
#include "xpvlc.h"
#include <stdlib.h>
#include <math.h>
float strtof(const char *s, char **end) { return (float)strtod(s, end); }
long lroundf(float x) { return (long)(x < 0 ? ceil(x - 0.5) : floor(x + 0.5)); }
long long llroundf(float x) { return (long long)(x < 0 ? ceil(x - 0.5) : floor(x + 0.5)); }
wchar_t *wmemchr(const wchar_t *s, wchar_t c, size_t n) { for (; n; n--, s++) if (*s == c) return (wchar_t *)s; return NULL; }
int snwprintf(wchar_t *out, size_t n, const wchar_t *fmt, ...)      /* (always ended; the length, or -1 if it did not fit) */
{
    va_list a; int r;
    va_start(a, fmt); r = _vsnwprintf(out, n, fmt, a); va_end(a); if (n) out[n - 1] = 0;
    return r >= 0 && (size_t)r < n ? r : -1;
}
typedef struct { long long quot, rem; } lldiv_t;
lldiv_t lldiv(long long a, long long b) { lldiv_t r; r.quot = a / b; r.rem = a % b; return r; }
long lround(double x) { return (long)(x < 0 ? ceil(x - 0.5) : floor(x + 0.5)); }
/* (Windows 7's sensors, for pictures that follow the turning of a tablet) */
#include <windows.h>
void *HookWindowsSensors(void *vd, HWND w) { (void)vd; (void)w; return NULL; }
void UnhookWindowsSensors(void *s) { (void)s; }
/* (DirectWrite, of Windows Vista: the font plugin goes on with GDI when it does not start) */
int InitDWrite(void *f) { (void)f; return -1; }
int ReleaseDWrite(void *f) { (void)f; return 0; }
const void *DWrite_GetFamily(void *f, const char *n) { (void)f; (void)n; return NULL; }
void *DWrite_GetFallbacks(void *f, const char *n, unsigned c) { (void)f; (void)n; (void)c; return NULL; }
int DWrite_GetFontStream(void *f, int i, void **s) { (void)f; (void)i; (void)s; return -1; }
