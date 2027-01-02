/* math99.h: C99's math.h, sys/stat.h, errno.h and time.h where the C library of Windows XP has less (c99.c) */
#ifndef PIXP_MATH99_H
#define PIXP_MATH99_H
#include <math.h>
#include <float.h>
#include <errno.h>
#include <time.h>
#include <sys/types.h>
#include <sys/stat.h>
double rint(double x), round(double x), trunc(double x), exp2(double x), log2(double x), fmin(double x, double y), fmax(double x, double y), copysign(double x, double y), scalbn(double x, int n), hypot(double x, double y);
float rintf(float x), roundf(float x), truncf(float x), exp2f(float x), fminf(float x, float y), fmaxf(float x, float y), copysignf(float x, float y), hypotf(float x, float y), erff(float x), asinhf(float x);
#define frexpf(x, e) ((float)frexp(x, e))
#define FP_NAN 0
#define FP_INFINITE 1
#define FP_ZERO 2
#define FP_SUBNORMAL 3
#define FP_NORMAL 4
#define fpclassify(x) __builtin_fpclassify(FP_NAN, FP_INFINITE, FP_NORMAL, FP_SUBNORMAL, FP_ZERO, x)
#define isnormal(x) (fpclassify(x) == FP_NORMAL)
#ifndef ETIMEDOUT       /* (the numbers of Microsoft's newer C run-times) */
#define EADDRINUSE 100
#define EADDRNOTAVAIL 101
#define EAFNOSUPPORT 102
#define EALREADY 103
#define ECONNABORTED 106
#define ECONNREFUSED 107
#define ECONNRESET 108
#define EHOSTUNREACH 110
#define EINPROGRESS 112
#define EISCONN 113
#define EMSGSIZE 115
#define ENETUNREACH 118
#define ENOBUFS 119
#define ENOPROTOOPT 123
#define ENOTCONN 126
#define ENOTSOCK 128
#define ENOTSUP 129
#define EOPNOTSUPP 130
#define EOVERFLOW 132
#define EPROTO 134
#define EPROTONOSUPPORT 135
#define ETIMEDOUT 138
#define EWOULDBLOCK 140
#endif
#ifndef PIXP_NO_TIMESPEC
struct timespec { time_t tv_sec; long tv_nsec; };
#endif
struct _stat64 {        /* (the C library's own is struct __stat64) */
    _dev_t st_dev; _ino_t st_ino; unsigned short st_mode; short st_nlink, st_uid, st_gid; _dev_t st_rdev;
    __int64 st_size; __time64_t st_atime, st_mtime, st_ctime;
};
#ifndef PIXP_NO_TIMESPEC
static __inline struct tm *gmtime_r(const time_t *t, struct tm *out) { struct tm *g = gmtime(t); return g ? (*out = *g, out) : 0; }
static __inline struct tm *localtime_r(const time_t *t, struct tm *out) { struct tm *g = localtime(t); return g ? (*out = *g, out) : 0; }
#endif
#endif
