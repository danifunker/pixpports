/* xpvlc.h: first in every file of VLC: what Windows XP SP1 and its msvcrt.dll lack (xpvlc.c has the functions) */
#if !defined(PIXP_XPVLC_H) && !defined(__ASSEMBLER__)
#define PIXP_XPVLC_H
#include <nt4c99.h>
#include <stdint.h>
#include <inttypes.h>
#include <math99.h>
#include <limits.h>
#include <time.h>
#include <io.h>
#include <direct.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <string.h>
#include <wchar.h>
typedef int mode_t;
#ifdef __cplusplus
extern "C" {
#endif
size_t strnlen(const char *s, size_t n);
#ifndef __cplusplus
float strtof(const char *s, char **end);
long lround(double x);
long lroundf(float x);
long long llroundf(float x);
wchar_t *wmemchr(const wchar_t *s, wchar_t c, size_t n);
#endif
int snwprintf(wchar_t *out, size_t n, const wchar_t *fmt, ...);
#ifdef __cplusplus
}
#endif
#define strcasecmp _stricmp
#define strncasecmp _strnicmp
#ifndef S_ISDIR
#define S_ISDIR(m) (((m) & _S_IFMT) == _S_IFDIR)
#define S_ISREG(m) (((m) & _S_IFMT) == _S_IFREG)
#define S_ISBLK(m) 0
#define S_IFBLK 0x6000
#ifndef S_IFIFO
#define S_IFIFO _S_IFIFO
#endif
#endif
#ifndef isless
#define isless(a, b) __builtin_isless(a, b)
#define isgreater(a, b) __builtin_isgreater(a, b)
#define isgreaterequal(a, b) __builtin_isgreaterequal(a, b)
#define islessequal(a, b) __builtin_islessequal(a, b)
#define nanf(s) __builtin_nanf("")
#endif
#ifndef SHUT_RDWR
#define SHUT_RD 0
#define SHUT_WR 1
#define SHUT_RDWR 2
#endif
#define LOAD_LIBRARY_SEARCH_SYSTEM32 0x800
#ifndef S_IRUSR
#define S_IRUSR _S_IREAD
#define S_IWUSR _S_IWRITE
#define S_IRWXU (_S_IREAD | _S_IWRITE | _S_IEXEC)
#endif
#ifndef PRIuFAST8
#define PRIuFAST8 "u"
#define PRIuFAST16 "u"
#define PRIuFAST32 "u"
#define PRIuFAST64 "llu"
#endif
#ifndef SSIZE_MAX
#define SSIZE_MAX (((size_t)-1) >> 1)
#endif
#define WINAPI_FAMILY_PARTITION(x) (x)      /* (of Windows 8: no app of its shop, this) */
#define WINAPI_PARTITION_DESKTOP 1
#endif
