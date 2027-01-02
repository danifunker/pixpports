/* xpmath.h: msvcrt.dll of PiXPSP1 is wrong at the edges (../common/test/msvcrt-edge.md): atan2 of zeros, the sign of floor's zero, a huge
   exponent of ldexp, and the tiniest numbers. (sin, cos and tan of more than 2.2e8 stay wrong: NULL in SQL.) */
#ifndef XPMATH_H
#define XPMATH_H
#include "../../common/xp/math99.h"
#ifndef signbit
#define signbit(x) __builtin_signbit(x)
#endif
double xpm_atan2(double, double), xpm_floor(double), xpm_ldexp(double, int), xpm_acos(double), xpm_asin(double), acosh(double), asinh(double), atanh(double);
#define atan2 xpm_atan2
#define floor xpm_floor
#define ldexp xpm_ldexp
#define acos xpm_acos
#define asin xpm_asin
/* The shell's console: XP's C library has no UTF-8 modes, so it goes by ReadConsoleW and WriteConsoleW, and only where there is a real console
   (_isatty says yes to NUL too). WriteConsoleW takes less than 64 KB at once. */
#define SQLITE_USE_W32_FOR_CONSOLE_IO 1
#define _O_WTEXT _O_BINARY
#define _O_U8TEXT _O_BINARY
#ifndef ENABLE_VIRTUAL_TERMINAL_PROCESSING
#define ENABLE_VIRTUAL_TERMINAL_PROCESSING 4
#endif
int xpm_isatty(int);
#ifdef SHELL_CONSOLE
#include <windows.h>
#include <io.h>
BOOL xpm_write(HANDLE, const wchar_t *, DWORD, DWORD *, void *);
#undef WriteConsoleW
#define WriteConsoleW xpm_write
#define _isatty xpm_isatty
#endif
#endif
