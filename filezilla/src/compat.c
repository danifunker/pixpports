/* compat.c: what FileZilla, wxWidgets and the libraries of ../libs.sh ask of the C library and msvcrt.dll of Windows XP has not */
#define __p__wenviron hide__p__wenviron
#define _create_locale hide_create_locale
#define _free_locale hide_free_locale
#define _wcstol_l hide_wcstol_l
#define _wcstoul_l hide_wcstoul_l
#define _wcstod_l hide_wcstod_l
#define _get_timezone hide_get_timezone
#define _wsopen hide_wsopen
#define _wsopen_dispatch hide_wsopen_dispatch
#define rand_s hiderand_s
#define _set_invalid_parameter_handler hide_set_invalid_parameter_handler
#define _errno hide_errno
#include <windows.h>
#include <stddef.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <wchar.h>
#include <locale.h>
#undef __p__wenviron
#undef _create_locale
#undef _free_locale
#undef _wcstol_l
#undef _wcstoul_l
#undef _wcstod_l
#undef _get_timezone
#undef _wsopen
#undef _wsopen_dispatch
#undef rand_s
#undef _set_invalid_parameter_handler
#undef _errno
#pragma comment(linker, "/alternatename:strdup=_strdup")
#pragma comment(linker, "/alternatename:open=_open")
#pragma comment(linker, "/alternatename:fdopen=_fdopen")
#pragma warning(disable: 4273 4210)
typedef struct _iobuf FILE_;
int __cdecl vfprintf(FILE_ *, const char *, va_list);
int __cdecl _vsnprintf(char *, size_t, const char *, va_list);
/* _vscprintf, which the msvcrt.lib of the 32-bit port has not */
static int length_of(const char *fmt, va_list a)
{
    size_t n = 2048; int k;
    for (;;) { char *b = (char *)malloc(n); va_list c; if (!b) return -1; c = a; k = _vsnprintf(b, n, fmt, c); free(b); if (k >= 0) return k; n *= 2; if (n > 0x4000000) return -1; }
}

/* fprintf and snprintf of the libraries that clang compiled (ruststdwinnt4 calls its snprintf so) */
static int __cdecl pixp_fprintf(FILE_ *f, const char *fmt, ...) { int n; va_list a; va_start(a, fmt); n = vfprintf(f, fmt, a); va_end(a); return n; }
void *__imp_fprintf = (void *)pixp_fprintf;
/* (sizes of C99 in a format, %zu and %lld, in the way of msvcrt.dll) */
static const char *old_format(char *b, size_t n, const char *f)
{
    char *o = b, *e = b + n - 8;
    while (*f && o < e) {
        if (*f != '%') { *o++ = *f++; continue; }
        *o++ = *f++;
        while (*f && strchr("-+ #0123456789.*", *f) && o < e) *o++ = *f++;
        if ((f[0] == 'l' && f[1] == 'l') || *f == 'j') { memcpy(o, "I64", 3); o += 3; f += *f == 'j' ? 1 : 2; }
        else if (*f == 'z' || *f == 't') { if (sizeof(size_t) == 8) { memcpy(o, "I64", 3); o += 3; } f++; }
        else if (f[0] == 'h' && f[1] == 'h') f += 1;
        if (*f) *o++ = *f++;
    }
    *o = 0;
    return b;
}
int __cdecl nt4_vsnprintf(char *out, size_t n, const char *fmt, va_list a)
{
    char b[1024]; int k = length_of(fmt = old_format(b, sizeof b, fmt), a);
    if (n) { _vsnprintf(out, n, fmt, a); if (k < 0 || (size_t)k >= n) out[n - 1] = 0; }
    return k;
}
int __cdecl nt4_snprintf(char *out, size_t n, const char *fmt, ...) { int k; va_list a; va_start(a, fmt); k = nt4_vsnprintf(out, n, fmt, a); va_end(a); return k; }

int __cdecl nt4_fprintf(FILE_ *f, const char *fmt, ...) { int n; va_list a; va_start(a, fmt); { char b[1024]; n = vfprintf(f, old_format(b, sizeof b, fmt), a); } va_end(a); return n; }
int __cdecl nt4_sprintf(char *out, const char *fmt, ...) { int k; va_list a; va_start(a, fmt); k = nt4_vsnprintf(out, 0x7FFFFFFF, fmt, a); va_end(a); return k; }
int __cdecl fgetpos(FILE_ *, __int64 *);
__int64 __cdecl ftello64(FILE_ *f) { __int64 at; return fgetpos(f, &at) ? -1 : at; }
void *__imp__snprintf = (void *)nt4_snprintf;
/* (folders of certificates: FileZilla gives none) */
void *__cdecl _wopendir(const wchar_t *n) { (void)n; return 0; }
void *__cdecl _wreaddir(void *d) { (void)d; return 0; }
int __cdecl _wclosedir(void *d) { (void)d; return 0; }

/* thread-locals of GnuTLS: the directory by which the loader makes them */
#pragma section(".CRT$XLA", long, read)
#pragma section(".CRT$XLZ", long, read)
#pragma section(".tls", long, read, write)
#pragma section(".tls$ZZZ", long, read, write)
__declspec(allocate(".CRT$XLA")) void *pixp_xl_a = 0;
__declspec(allocate(".CRT$XLZ")) void *pixp_xl_z = 0;
__declspec(allocate(".tls")) char _tls_start = 0;
__declspec(allocate(".tls$ZZZ")) char _tls_end = 0;
unsigned long _tls_index = 0;
extern const struct pixp_tls { void *start, *end, *index, *callbacks; unsigned long fill, flags; } _tls_used;
const struct pixp_tls _tls_used = { &_tls_start, &_tls_end, &_tls_index, &pixp_xl_z, 0, 0 };
#pragma comment(linker, "/include:_tls_used")

typedef void (__cdecl *handler)(const wchar_t *, const wchar_t *, const wchar_t *, unsigned, unsigned *);
handler __cdecl _set_invalid_parameter_handler(handler h) { (void)h; return 0; }
BOOLEAN NTAPI SystemFunction036(void *, ULONG);
int __cdecl rand_s(unsigned *out) { return SystemFunction036(out, sizeof *out) ? 0 : 22; }
int __cdecl _wsopen(const wchar_t *, int, int, ...);
int *__cdecl _errno(void);
int __cdecl _wsopen_dispatch(const wchar_t *name, int flags, int share, int mode, int *fd, int secure) { (void)secure; *fd = _wsopen(name, flags, share, mode); return *fd < 0 ? *_errno() : 0; }
__declspec(dllimport) extern long _timezone;
__declspec(dllimport) extern wchar_t **_wenviron;
int __cdecl _get_timezone(long *t) { *t = _timezone; return 0; }
wchar_t ***__cdecl __p__wenviron(void) { return &_wenviron; }

/* numbers in the way of C whatever the language: the only locale that wxWidgets makes */
static int c_locale;
void *__cdecl _create_locale(int what, const char *name) { (void)what; (void)name; return &c_locale; }
void __cdecl _free_locale(void *l) { (void)l; }
long __cdecl _wcstol_l(const wchar_t *s, wchar_t **end, int base, void *l) { (void)l; return wcstol(s, end, base); }
unsigned long __cdecl _wcstoul_l(const wchar_t *s, wchar_t **end, int base, void *l) { (void)l; return wcstoul(s, end, base); }
double __cdecl _wcstod_l(const wchar_t *s, wchar_t **end, void *l)
{
    wchar_t b[128], *e; double d; size_t i; char point = *localeconv()->decimal_point;
    (void)l;
    for (i = 0; i < 127 && s[i]; i++) b[i] = s[i] == '.' ? (wchar_t)point : s[i] == point ? L'?' : s[i];
    b[i] = 0; d = wcstod(b, &e);
    if (end) *end = (wchar_t *)s + (e - b);
    return d;
}
