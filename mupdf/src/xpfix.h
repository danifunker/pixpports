/* xpfix.h: first in every file of MuPDF */
#ifndef PIXP_XPFIX_H
#define PIXP_XPFIX_H
#include <intrin.h>     /* (before the headers of XP, which define some of its names as macros) */
#include <nt4c99.h>
#include <sal.h>
#include <math.h>
#include <time.h>
#include <float.h>
#include <string.h>
long long _ftelli64(FILE *f);
int _fseeki64(FILE *f, long long at, int from);
int _chsize_s(int fd, long long size);
time_t _mkgmtime(struct tm *t);
size_t strnlen(const char *s, size_t n);
#ifndef FP_ZERO         /* C99's fpclassify, which msvcrt.dll has as _fpclass */
#define FP_NAN 0
#define FP_INFINITE 1
#define FP_ZERO 2
#define FP_SUBNORMAL 3
#define FP_NORMAL 4
static __inline int pixp_fpclassify(double x)
{
    int c = _fpclass(x);
    return c & (_FPCLASS_SNAN | _FPCLASS_QNAN) ? FP_NAN : c & (_FPCLASS_NINF | _FPCLASS_PINF) ? FP_INFINITE :
        c & (_FPCLASS_NZ | _FPCLASS_PZ) ? FP_ZERO : c & (_FPCLASS_ND | _FPCLASS_PD) ? FP_SUBNORMAL : FP_NORMAL;
}
#define fpclassify(x) pixp_fpclassify(x)
#endif
#endif
