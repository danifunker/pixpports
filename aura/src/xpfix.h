/* xpfix.h: first in every file of Aura */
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
#include "math99.h"
#include <limits.h>
double log1p(double x), expm1(double x), cbrt(double x), asinh(double x), acosh(double x), atanh(double x);
long lrint(double x);
float cbrtf(float x), strtof(const char *s, char **end);
#define signbit(x) __builtin_signbit((double)(x))
#undef OVERFLOW   /* (math.h's, for matherr) */
#undef UNDERFLOW
#undef DOMAIN
#define MBEDTLS_CONFIG_FILE "aura_mbedtls_config.h"
#define TF_PSA_CRYPTO_CONFIG_FILE "aura_crypto_config.h"
#ifndef S_ISDIR
#define S_ISDIR(m) (((m) & _S_IFMT) == _S_IFDIR)
#endif
#endif
