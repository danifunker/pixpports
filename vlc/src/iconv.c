/* iconv.c: see iconv.h. One character at a time: in, as Unicode, out. */
#include "xpvlc.h"
#include "iconv.h"
#include <windows.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>
enum { U16LE = 1200, U16BE = 1201, U32LE = 12000, U32BE = 12001, U8 = 65001 };   /* (Windows' numbers; these five are done here) */
typedef struct { unsigned from, to; int translit, ignore; } cv;

static unsigned page(const char *n, int *translit, int *ignore)
{
    static const struct { const char *n; unsigned cp; } T[] = {
        {"UTF-8", U8}, {"UTF8", U8}, {"UTF-16LE", U16LE}, {"UCS-2LE", U16LE}, {"UTF-16", U16LE}, {"UTF-16BE", U16BE}, {"UCS-2BE", U16BE}, {"UCS2BE", U16BE},
        {"UTF-32LE", U32LE}, {"UCS-4LE", U32LE}, {"UTF-32BE", U32BE}, {"UCS-4BE", U32BE}, {"ASCII", 20127}, {"US-ASCII", 20127}, {"LATIN1", 28591}, {"MACINTOSH", 10000},
        {"Shift_JIS", 932}, {"SHIFT-JIS", 932}, {"SJIS", 932}, {"GBK", 936}, {"GB2312", 936}, {"GB18030", 54936}, {"EUC-CN", 936}, {"BIG5", 950}, {"Big5-HKSCS", 950},
        {"EUC-JP", 20932}, {"EUC-KR", 949}, {"KOI8-R", 20866}, {"KOI8-U", 21866}, {"TIS-620", 874}, {"VISCII", 1258}, {"ISO-2022-JP", 50220}, {"ISO-2022-KR", 50225} };
    char b[40]; unsigned i; const char *s = strstr(n, "//"); size_t k = s ? (size_t)(s - n) : strlen(n);
    if (s) { if (strstr(s, "TRANSLIT")) *translit = 1; if (strstr(s, "IGNORE")) *ignore = 1; }
    if (k >= sizeof b) return 0;
    memcpy(b, n, k); b[k] = 0;
    for (i = 0; i < sizeof T / sizeof *T; i++) if (!_stricmp(b, T[i].n)) return T[i].cp;
    if (!k) return GetACP();
    if (!_strnicmp(b, "ISO", 3)) { const char *p = strstr(b, "8859"); if (p && p[4] && atoi(p + 5)) return 28590 + atoi(p + 5); }
    if (!_strnicmp(b, "WINDOWS", 7)) return atoi(b + 7 + (b[7] == '-'));
    if (!_strnicmp(b, "CP", 2)) return atoi(b + 2 + (b[2] == '-'));
    return 0;
}
iconv_t iconv_open(const char *to, const char *from)
{
    cv c = {0}, *r; CPINFO i; unsigned k, p[2];
    p[0] = c.from = page(from, &c.translit, &c.ignore); p[1] = c.to = page(to, &c.translit, &c.ignore);
    for (k = 0; k < 2; k++)
        if (!p[k] || (p[k] != U16LE && p[k] != U16BE && p[k] != U32LE && p[k] != U32BE && p[k] != U8 && (!GetCPInfo(p[k], &i) || i.MaxCharSize > 4))) { errno = EINVAL; return (iconv_t)-1; }
    if (!(r = malloc(sizeof *r))) return (iconv_t)-1;
    *r = c; return r;
}
int iconv_close(iconv_t cd) { free(cd); return 0; }

/* one character of S (N bytes) to *U: how many bytes it has; 0: cut off; -1: no character */
static int get(unsigned cp, const unsigned char *s, size_t n, unsigned *u)
{
    wchar_t w[3]; int k, i, m; CPINFO ci;
    switch (cp) {
    case U32LE: case U32BE:
        if (n < 4) return 0;
        *u = cp == U32LE ? s[0] | s[1] << 8 | s[2] << 16 | (unsigned)s[3] << 24 : s[3] | s[2] << 8 | s[1] << 16 | (unsigned)s[0] << 24;
        return *u < 0x110000 && (*u & ~0x7ffu) != 0xd800 ? 4 : -1;
    case U16LE: case U16BE:
        if (n < 2) return 0;
        i = cp == U16BE; *u = s[i] | s[!i] << 8;
        if ((*u & 0xfc00) == 0xdc00) return -1;
        if ((*u & 0xfc00) != 0xd800) return 2;
        if (n < 4) return 0;
        m = s[2 + i] | s[2 + !i] << 8; if ((m & 0xfc00) != 0xdc00) return -1;
        *u = 0x10000 + ((*u & 0x3ff) << 10) + (m & 0x3ff); return 4;
    case U8:
        if (s[0] < 0x80) { *u = s[0]; return 1; }
        k = s[0] >= 0xf0 ? 4 : s[0] >= 0xe0 ? 3 : 2; if (s[0] < 0xc2 || s[0] > 0xf4) return -1;
        *u = s[0] & (0x7f >> k);
        for (i = 1; i < k; i++) { if ((size_t)i >= n) return 0; if ((s[i] & 0xc0) != 0x80) return -1; *u = *u << 6 | (s[i] & 0x3f); }
        return *u >= (k == 2 ? 0x80u : k == 3 ? 0x800u : 0x10000u) && *u < 0x110000 && (*u & ~0x7ffu) != 0xd800 ? k : -1;
    }
    m = GetCPInfo(cp, &ci) ? (int)ci.MaxCharSize : 1;
    for (k = 1; k <= m; k++) {
        if ((size_t)k > n) return 0;
        i = MultiByteToWideChar(cp, MB_ERR_INVALID_CHARS, (const char *)s, k, w, 3);
        if (i == 1 && !(k < m && IsDBCSLeadByteEx(cp, s[0]))) { *u = w[0]; return k; }
        if (i == 2 && (w[0] & 0xfc00) == 0xd800) { *u = 0x10000 + ((w[0] & 0x3ff) << 10) + (w[1] & 0x3ff); return k; }
    }
    return -1;
}
/* U as bytes in B: how many; -1: not in that code page */
static int put(const cv *c, unsigned u, unsigned char *b)
{
    wchar_t w[2]; int n = 1, k; BOOL lost = FALSE;
    switch (c->to) {
    case U32LE: b[0] = u; b[1] = u >> 8; b[2] = u >> 16; b[3] = 0; return 4;
    case U32BE: b[3] = u; b[2] = u >> 8; b[1] = u >> 16; b[0] = 0; return 4;
    case U8:
        if (u < 0x80) { b[0] = u; return 1; }
        if (u < 0x800) { b[0] = 0xc0 | u >> 6; b[1] = 0x80 | (u & 0x3f); return 2; }
        if (u < 0x10000) { b[0] = 0xe0 | u >> 12; b[1] = 0x80 | (u >> 6 & 0x3f); b[2] = 0x80 | (u & 0x3f); return 3; }
        b[0] = 0xf0 | u >> 18; b[1] = 0x80 | (u >> 12 & 0x3f); b[2] = 0x80 | (u >> 6 & 0x3f); b[3] = 0x80 | (u & 0x3f); return 4;
    }
    w[0] = (wchar_t)u; if (u >= 0x10000) { w[0] = 0xd800 | (u - 0x10000) >> 10; w[1] = 0xdc00 | (u & 0x3ff); n = 2; }
    if (c->to == U16LE || c->to == U16BE) { for (k = 0; k < n; k++) { b[2 * k + (c->to == U16BE)] = w[k] & 255; b[2 * k + (c->to != U16BE)] = w[k] >> 8; } return 2 * n; }
    k = WideCharToMultiByte(c->to, c->translit ? 0 : WC_NO_BEST_FIT_CHARS, w, n, (char *)b, 8, NULL, &lost);
    return k > 0 && (c->translit || !lost) ? k : -1;
}
size_t iconv(iconv_t cd, const char **in, size_t *inleft, char **out, size_t *outleft)
{
    const cv *c = cd; unsigned char b[8]; unsigned u; int k, n; size_t lost = 0;
    if (!in || !*in) return 0;
    while (*inleft) {
        k = get(c->from, (const unsigned char *)*in, *inleft, &u);
        if (k == 0) { errno = EINVAL; return (size_t)-1; }
        n = k < 0 ? -1 : put(c, u, b);
        if (n < 0) { if (!c->ignore) { errno = EILSEQ; return (size_t)-1; } lost++; if (k < 0) k = 1; n = 0; }
        if ((size_t)n > *outleft) { errno = E2BIG; return (size_t)-1; }
        memcpy(*out, b, n); *out += n; *outleft -= n; *in += k; *inleft -= k;
    }
    return lost;
}
