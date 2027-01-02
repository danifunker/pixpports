/* xpmath.c: see xpmath.h */
#include "xpmath.h"
#undef atan2
#undef floor
#undef ldexp
#undef acos
#undef asin
double xpm_acos(double x) { return x > -1e-290 && x < 1e-290 ? 1.5707963267948966 : acos(x); }
double xpm_asin(double x) { return x > -1e-290 && x < 1e-290 ? x : asin(x); }
double xpm_atan2(double y, double x) { return y != 0 || x != x ? atan2(y, x) : copysign(1.0, x) > 0 ? y : copysign(3.141592653589793, y); }
double xpm_floor(double x) { return x >= 0 && x < 1 ? 0.0 * x + 0.0 : floor(x); }
double xpm_ldexp(double x, int n) { return ldexp(x, n > 5000 ? 5000 : n < -5000 ? -5000 : n); }

#include <windows.h>
#include <io.h>
int xpm_isatty(int fd) { DWORD m; return _isatty(fd) && GetConsoleMode((HANDLE)_get_osfhandle(fd), &m); }
BOOL xpm_write(HANDLE h, const wchar_t *s, DWORD n, DWORD *w, void *r)
{
    DWORD k, d; *w = 0;
    while (n) {
        k = n > 8000 ? 8000 : n; if (k < n && s[k - 1] >= 0xd800 && s[k - 1] < 0xdc00) k--;
        if (!WriteConsoleW(h, s, k, &d, r)) return FALSE;
        s += k; n -= k; *w += k;
    }
    return TRUE;
}

/* (the formulas of fdlibm's s_asinh.c, e_acosh.c and e_atanh.c, with log1p by Kahan's) */
static double l1p(double x) { volatile double u = 1 + x; return u == 1 ? x : log(u) * (x / (u - 1)); }
double asinh(double x) { double a = fabs(x), r; if (x - x != 0 || x == 0) return x; r = a > 268435456.0 ? log(a) + 0.6931471805599453 : l1p(a + a * a / (1 + sqrt(1 + a * a))); return x < 0 ? -r : r; }
double acosh(double x) { double t = x - 1; return x < 1 ? sqrt(-1.0) : x > 268435456.0 ? log(x) + 0.6931471805599453 : l1p(t + sqrt(2 * t + t * t)); }
double atanh(double x) { double a = fabs(x), r = 0.5 * l1p(2 * a / (1 - a)); return x == 0 ? x : x < 0 ? -r : r; }
