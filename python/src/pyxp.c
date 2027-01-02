/* pyxp.c: the functions of pyxp.h and pathcch.h */
#include "pyxp.h"
#include "pathcch.h"
#include <wctype.h>

/* strings and files, as the C run-time's secure ones: the error number, and an empty string with it */
int wcscat_s(wchar_t *out, size_t n, const wchar_t *in)
{
    size_t a; if (!out || !n) return EINVAL;
    for (a = 0; a < n && out[a]; a++) ;
    if (a == n) { out[0] = 0; return EINVAL; }
    { int e = wcscpy_s(out + a, n - a, in); if (e) out[0] = 0; return e; }
}
int wcsncat_s(wchar_t *out, size_t n, const wchar_t *in, size_t count)
{
    size_t a; if (!out || !n) return EINVAL;
    for (a = 0; a < n && out[a]; a++) ;
    if (a == n) { out[0] = 0; return EINVAL; }
    { int e = wcsncpy_s(out + a, n - a, in, count); if (e && count != _TRUNCATE) out[0] = 0; return e; }
}
size_t wcsnlen_s(const wchar_t *s, size_t n) { size_t i = 0; if (!s) return 0; while (i < n && s[i]) i++; return i; }
wchar_t *wcstok_s(wchar_t *s, const wchar_t *sep, wchar_t **at)
{
    wchar_t *b = s ? s : *at; b += wcsspn(b, sep);
    if (!*b) { *at = b; return NULL; }
    { wchar_t *e = b + wcscspn(b, sep); if (*e) *e++ = 0; *at = e; return b; }
}
int memcpy_s(void *out, size_t n, const void *in, size_t count)
{
    if (!count) return 0;
    if (!out) return EINVAL;
    if (!in || n < count) { memset(out, 0, n); return in ? ERANGE : EINVAL; }
    memcpy(out, in, count); return 0;
}
size_t fread_s(void *out, size_t n, size_t size, size_t count, FILE *f)
{
    if (!size || !count) return 0;
    if (count > n / size) { errno = ERANGE; return 0; }
    return fread(out, size, count, f);
}
int _vsnwprintf_s(wchar_t *out, size_t n, size_t count, const wchar_t *fmt, va_list a)
{
    int r; size_t m = count < n ? count : n; if (!out || !n) { errno = EINVAL; return -1; }
    r = _vsnwprintf(out, m, fmt, a);
    if (r >= 0 && (size_t)r < n) { out[r] = 0; return r; }
    if (count == _TRUNCATE || count < n) { out[count < n ? count : n - 1] = 0; return -1; }
    out[0] = 0; errno = ERANGE; return -1;
}
int _snwprintf_s(wchar_t *out, size_t n, size_t count, const wchar_t *fmt, ...) { int r; va_list a; va_start(a, fmt); r = _vsnwprintf_s(out, n, count, fmt, a); va_end(a); return r; }
int swprintf_s(wchar_t *out, size_t n, const wchar_t *fmt, ...) { int r; va_list a; va_start(a, fmt); r = _vsnwprintf_s(out, n, n, fmt, a); va_end(a); return r; }
int vfwprintf_s(FILE *f, const wchar_t *fmt, va_list a) { return vfwprintf(f, fmt, a); }
int _wfopen_s(FILE **out, const wchar_t *name, const wchar_t *mode) { *out = _wfopen(name, mode); return *out ? 0 : errno; }
int _wputenv_s(const wchar_t *name, const wchar_t *value)
{
    size_t n; wchar_t *s; int r; if (!name || !value) return EINVAL;
    n = wcslen(name) + wcslen(value) + 2; if (!(s = malloc(n * sizeof *s))) return ENOMEM;
    wcscpy(s, name); wcscat(s, L"="); wcscat(s, value); r = _wputenv(s); free(s); return r ? errno : 0;
}
int _wdupenv_s(wchar_t **out, size_t *n, const wchar_t *name)
{
    const wchar_t *v = _wgetenv(name); *out = NULL; if (n) *n = 0;
    if (!v) return 0;
    if (!(*out = _wcsdup(v))) return ENOMEM;
    if (n) *n = wcslen(v) + 1;
    return 0;
}

DWORD WINAPI GetActiveProcessorCount(WORD group) { SYSTEM_INFO s; (void)group; GetSystemInfo(&s); return s.dwNumberOfProcessors; }

/* paths. The root is C:\ or C:, \, \\server\share\, or one of these after \\?\ (\\?\UNC\ for a server) */
#define slash(c) ((c) == L'\\' || (c) == L'/')
static const wchar_t *root_end(const wchar_t *p)
{
    int unc = 0, i;
    if (p[0] == L'\\' && p[1] == L'\\' && p[2] == L'?' && p[3] == L'\\') {
        if (!_wcsnicmp(p + 4, L"UNC\\", 4)) { p += 8; unc = 1; }
        else if (!_wcsnicmp(p + 4, L"Volume{", 7)) { p += 4; while (*p && *p != L'\\') p++; return *p ? p + 1 : p; }
        else if (iswalpha(p[4]) && p[5] == L':') p += 4;
        else return p + 4;
    } else if (p[0] == L'\\' && p[1] == L'\\') { p += 2; unc = 1; }
    if (unc) { for (i = 0; i < 2; i++) { while (*p && *p != L'\\') p++; if (*p) p++; } return p; }
    if (iswalpha(p[0]) && p[1] == L':') return p[2] == L'\\' ? p + 3 : p + 2;
    return p[0] == L'\\' ? p + 1 : p;
}
HRESULT WINAPI PathCchSkipRoot(const wchar_t *path, const wchar_t **end)
{
    if (!path || !end) return E_INVALIDARG;
    *end = root_end(path); return *end == path ? E_INVALIDARG : S_OK;
}
HRESULT WINAPI PathCchCanonicalizeEx(wchar_t *out, size_t n, const wchar_t *in, ULONG flags)
{
    size_t len = wcslen(in), r; wchar_t *t, *q; const wchar_t *p; (void)flags;
    if (!n || n > 0x8000) return E_INVALIDARG;
    if (!(t = malloc((len + 2) * sizeof *t))) return E_OUTOFMEMORY;
    r = root_end(in) - in; memcpy(t, in, r * sizeof *t); q = t + r; p = in + r;
    while (*p) {
        const wchar_t *e = p; size_t k; while (*e && *e != L'\\') e++;
        k = e - p;
        if (k == 1 && p[0] == L'.') { if (!*e && q > t + r && q[-1] == L'\\') q--; }
        else if (k == 2 && p[0] == L'.' && p[1] == L'.') {
            if (q > t + r) { if (q[-1] == L'\\') q--; while (q > t + r && q[-1] != L'\\') q--; }
            if (!*e && q > t + r && q[-1] == L'\\') q--;
        } else { memcpy(q, p, k * sizeof *q); q += k; if (*e) *q++ = L'\\'; }
        p = *e ? e + 1 : e;
    }
    *q = 0;
    if (!t[0]) wcscpy(t, L"\\");
    if (wcslen(t) >= n) { free(t); out[0] = 0; return HRESULT_FROM_WIN32(ERROR_INSUFFICIENT_BUFFER); }
    wcscpy(out, t); free(t); return S_OK;
}
HRESULT WINAPI PathCchCombineEx(wchar_t *out, size_t n, const wchar_t *a, const wchar_t *b, ULONG flags)
{
    wchar_t *t; HRESULT r; size_t la; const wchar_t *e;
    if (!a) a = L""; if (!b) b = L"";
    if (!(t = malloc((wcslen(a) + wcslen(b) + 2) * sizeof *t))) return E_OUTOFMEMORY;
    e = root_end(b);
    if (e != b && !(b[0] == L'\\' && b[1] != L'\\')) wcscpy(t, b);                     /* a path with a drive or server */
    else if (e != b) { la = root_end(a) - a; if (la && a[la - 1] == L'\\') la--; memcpy(t, a, la * sizeof *t); wcscpy(t + la, b); }
    else { wcscpy(t, a); la = wcslen(t); if (la && *b && t[la - 1] != L'\\') t[la++] = L'\\'; wcscpy(t + la, b); }
    r = PathCchCanonicalizeEx(out, n, t, flags); free(t); return r;
}

/* addresses and interfaces */
/* (not by WSAAddressToString, which knows IPv6 only where that is installed: XP comes without) */
const char *WSAAPI pixp_inet_ntop(int af, const void *in, char *out, size_t n)
{
    const unsigned char *b = in; char t[48], *o = t; int i, k, at = -1, len = 1;
    if (af == AF_INET) o += sprintf(o, "%d.%d.%d.%d", b[0], b[1], b[2], b[3]);
    else if (af == AF_INET6) {
        for (i = 0; i < 8; i++) {                               /* (the first of the longest runs of two zeros or more is ::) */
            for (k = i; k < 8 && !b[2 * k] && !b[2 * k + 1]; k++) ;
            if (k - i > len) { at = i; len = k - i; }
        }
        for (i = 0; i < 8; i++) {
            if (i == at) { o += sprintf(o, i + len == 8 ? "::" : ":"); i += len - 1; continue; }
            if (i) *o++ = ':';
            if (i == 6 && at == 0 && (len == 6 || (len == 5 && b[10] == 255 && b[11] == 255))) { o += sprintf(o, "%d.%d.%d.%d", b[12], b[13], b[14], b[15]); break; }
            o += sprintf(o, "%x", b[2 * i] << 8 | b[2 * i + 1]);
        }
    } else { WSASetLastError(WSAEAFNOSUPPORT); return NULL; }
    *o = 0; if ((size_t)(o - t) >= n) { WSASetLastError(ERROR_INSUFFICIENT_BUFFER); return NULL; }
    return strcpy(out, t);
}
int WSAAPI pixp_inet_pton(int af, const char *in, void *out)
{
    unsigned char b[16]; int i, k;
    if (af == AF_INET) {                                       /* (strictly four decimal numbers, which the system is not) */
        for (i = 0; i < 4; i++) {
            unsigned v = 0; for (k = 0; in[k] >= '0' && in[k] <= '9' && k < 4; k++) v = v * 10 + in[k] - '0';
            if (!k || k > 3 || v > 255 || (k > 1 && in[0] == '0') || in[k] != (i < 3 ? '.' : 0)) return 0;
            b[i] = (unsigned char)v; in += k + (i < 3);
        }
        memcpy(out, b, 4); return 1;
    }
    if (af == AF_INET6) {
        int at = 0, gap = -1; const char *p = in;
        memset(b, 0, 16);
        if (p[0] == ':') { if (p[1] != ':') return 0; p++; }
        while (*p) {
            unsigned v = 0; const char *s;
            if (*p == ':') { if (gap >= 0) return 0; gap = at; p++; if (!*p) break; if (*p == ':') return 0; continue; }
            if (at > 14) return 0;
            for (s = p, k = 0; isxdigit((unsigned char)*p) && k < 5; p++, k++) v = v * 16 + (*p <= '9' ? *p - '0' : (*p | 32) - 'a' + 10);
            if (*p == '.') { if (at > 12 || pixp_inet_pton(AF_INET, s, b + at) != 1) return 0; at += 4; p = ""; break; }
            if (!k || k > 4) return 0;
            b[at++] = (unsigned char)(v >> 8); b[at++] = (unsigned char)v;
            if (*p == ':') { p++; if (!*p) return 0; } else if (*p) return 0;
        }
        if (gap >= 0) { if (at > 14) return 0; memmove(b + 16 - (at - gap), b + gap, at - gap); memset(b + gap, 0, 16 - at); }
        else if (at != 16) return 0;
        memcpy(out, b, 16); return 1;
    }
    WSASetLastError(WSAEAFNOSUPPORT); return -1;
}
/* (XP answers with IPv6 addresses, and first, also where IPv6 is not installed and no such socket can be made, so that
   "python -m http.server" could not start; later Windows leaves them out, and so does this, unless only IPv6 is asked for) */
#undef getaddrinfo
int WSAAPI pixp_getaddrinfo(const char *host, const char *port, const struct addrinfo *hints, struct addrinfo **out)
{
    struct addrinfo **at, *a; SOCKET s; int e = getaddrinfo(host, port, hints, out), four = 0;
    if (e || (hints && hints->ai_family != AF_UNSPEC)) return e;
    for (a = *out; a; a = a->ai_next) four |= a->ai_family == AF_INET;
    if (!four) return 0;
    if ((s = socket(AF_INET6, SOCK_DGRAM, 0)) != INVALID_SOCKET) { closesocket(s); return 0; }
    for (at = out; (a = *at); )
        if (a->ai_family == AF_INET6) { *at = a->ai_next; a->ai_next = NULL; freeaddrinfo(a); } else at = &a->ai_next;
    return 0;
}
/* (the names XP has no function for are made as later Windows makes them: by type and number) */
static void if_name(const MIB_IFROW *r, char *out)
{
    const char *t = r->dwType == 6 ? "ethernet" : r->dwType == 24 ? "loopback" : r->dwType == 71 ? "wireless" : r->dwType == 23 ? "ppp" : r->dwType == 131 ? "tunnel" : "iftype";
    sprintf(out, "%s_%lu", t, r->dwIndex);
}
static MIB_IFTABLE *if_table(void)
{
    static DWORD (WINAPI *get)(MIB_IFTABLE *, ULONG *, BOOL);
    ULONG n = 0; MIB_IFTABLE *t = NULL; DWORD e;
    if (!get && !(get = (void *)GetProcAddress(LoadLibraryA("iphlpapi.dll"), "GetIfTable"))) return NULL;
    while ((e = get(t, &n, TRUE)) == ERROR_INSUFFICIENT_BUFFER) { free(t); if (!(t = malloc(n))) { SetLastError(ERROR_OUTOFMEMORY); return NULL; } }
    if (e) { free(t); SetLastError(e); return NULL; }
    return t;
}
DWORD WINAPI GetIfTable2Ex(int level, MIB_IF_TABLE2 **out)
{
    MIB_IFTABLE *t = if_table(); DWORD i; (void)level; if (!t) return GetLastError();
    if (!(*out = malloc(sizeof **out + t->dwNumEntries * sizeof(MIB_IF_ROW2)))) { free(t); return ERROR_OUTOFMEMORY; }
    (*out)->NumEntries = t->dwNumEntries;
    for (i = 0; i < t->dwNumEntries; i++) (*out)->Table[i].InterfaceIndex = (*out)->Table[i].InterfaceLuid = t->table[i].dwIndex;
    free(t); return 0;
}
void WINAPI FreeMibTable(void *t) { free(t); }
char *WSAAPI if_indextoname(unsigned index, char *name)
{
    MIB_IFTABLE *t = if_table(); DWORD i; char *r = NULL; if (!t) return NULL;
    for (i = 0; i < t->dwNumEntries; i++) if (t->table[i].dwIndex == index) { if_name(&t->table[i], name); r = name; break; }
    free(t); return r;
}
DWORD WINAPI ConvertInterfaceLuidToNameW(const ULONG *luid, wchar_t *out, size_t n)
{
    char a[IF_NAMESIZE]; size_t i; if (!if_indextoname(*luid, a)) return ERROR_FILE_NOT_FOUND;
    for (i = 0; a[i] && i + 1 < n; i++) out[i] = a[i];
    out[i] = 0; return 0;
}
unsigned int WSAAPI pixp_if_nametoindex(const char *name)
{
    MIB_IFTABLE *t = if_table(); DWORD i; unsigned r = 0; char a[IF_NAMESIZE]; if (!t) return 0;
    for (i = 0; i < t->dwNumEntries && !r; i++) { if_name(&t->table[i], a); if (!strcmp(a, name)) r = t->table[i].dwIndex; }
    free(t); return r;
}

double nextafter(double x, double y)
{
    union { double d; long long i; } u; u.d = x;
    if (x != x || y != y) return x + y;
    if (x == y) return y;
    if (x == 0) { u.i = 1; return y > 0 ? u.d : -u.d; }
    u.i += ((x < y) == (x > 0)) ? 1 : -1; return u.d;
}

const struct in6_addr in6addr_any = {{{0}}}, in6addr_loopback = {{{0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1}}};
BOOLEAN WINAPI SystemFunction036(void *buf, ULONG n);  /* RtlGenRandom */
int rand_s(unsigned *out) { return out && SystemFunction036(out, sizeof *out) ? 0 : EINVAL; }
int sprintf_s(char *out, size_t n, const char *fmt, ...)
{
    int r; va_list a; if (!out || !n) return -1;
    va_start(a, fmt); r = _vsnprintf(out, n, fmt, a); va_end(a);
    if (r < 0 || (size_t)r >= n) { out[0] = 0; errno = ERANGE; return -1; }
    return r;
}

/* ---- what msvcrt of PiXPSP1 gets wrong at the edges ---- (pyxp.h, in every file, renames these) */
#undef acos
#undef asin
#undef atan2
#undef ldexp
double pyxp_acos(double x) { return x > -1e-290 && x < 1e-290 ? 1.5707963267948966 : acos(x); }
double pyxp_asin(double x) { return x > -1e-290 && x < 1e-290 ? x : asin(x); }
double pyxp_atan2(double y, double x) { return y != 0 || x != x ? atan2(y, x) : _copysign(1.0, x) > 0 ? y : _copysign(3.141592653589793, y); }
double pyxp_ldexp(double x, int n) { return ldexp(x, n > 5000 ? 5000 : n < -5000 ? -5000 : n); }
