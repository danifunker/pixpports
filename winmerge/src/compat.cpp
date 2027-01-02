/* compat.cpp: what WinMerge 2011 asks for and the SDK of PiXPSP1 has not by name */
#include <windows.h>
#include <objidl.h>
#include <shlwapi.h>

/* (shlwapi.dll of XP exports these by number alone; the sources call them through the __imp_ pointers of the import library) */
static IStream *WINAPI mem_stream(const BYTE *p, UINT n)
{
    HGLOBAL h = GlobalAlloc(GMEM_MOVEABLE, 0);
    IStream *s = NULL;
    if (h && FAILED(CreateStreamOnHGlobal(h, TRUE, &s))) { GlobalFree(h); return NULL; }
    if (s && p && n) { LARGE_INTEGER z = {}; s->Write(p, n, NULL); s->Seek(z, STREAM_SEEK_SET, NULL); }
    return s;
}
static HRESULT WINAPI stream_reset(IStream *s) { LARGE_INTEGER z = {}; return s->Seek(z, STREAM_SEEK_SET, NULL); }
static HRESULT WINAPI stream_size(IStream *s, ULARGE_INTEGER *n) { STATSTG t; HRESULT r = s->Stat(&t, STATFLAG_NONAME); if (SUCCEEDED(r)) *n = t.cbSize; return r; }
static HRESULT WINAPI stream_write(IStream *s, const void *p, ULONG n) { ULONG k; HRESULT r = s->Write(p, n, &k); return SUCCEEDED(r) && k != n ? E_FAIL : r; }
/* "&File" -> "File"; "A&&B" -> "A&B"; the letter of the mnemonic comes back */
static WCHAR WINAPI strip_mnemonic(LPWSTR t)
{
    WCHAR c = 0, *d = t;
    for (; *t; ++t) {
        if (*t == '&' && t[1]) { ++t; if (*t != '&' && !c) c = *t; }
        *d++ = *t;
    }
    *d = 0;
    return c;
}
extern "C" {
IStream *(WINAPI *__imp_SHCreateMemStream)(const BYTE *, UINT) = mem_stream;
HRESULT (WINAPI *__imp_IStream_Reset)(IStream *) = stream_reset;
HRESULT (WINAPI *__imp_IStream_Size)(IStream *, ULARGE_INTEGER *) = stream_size;
HRESULT (WINAPI *__imp_IStream_Write)(IStream *, const void *, ULONG) = stream_write;
WCHAR (WINAPI *__imp_SHStripMneumonicW)(LPWSTR) = strip_mnemonic;
HRESULT WINAPI QISearch(void *that, LPCQITAB tab, REFIID iid, void **out)
{
    if (!out) return E_POINTER;
    for (LPCQITAB t = tab; t->piid; ++t)
        if (IsEqualIID(iid, *t->piid)) {
            IUnknown *u = reinterpret_cast<IUnknown *>(static_cast<char *>(that) + t->dwOffset);
            u->AddRef(); *out = u; return S_OK;
        }
    if (IsEqualIID(iid, IID_IUnknown)) {
        IUnknown *u = reinterpret_cast<IUnknown *>(static_cast<char *>(that) + tab->dwOffset);
        u->AddRef(); *out = u; return S_OK;
    }
    *out = NULL;
    return E_NOINTERFACE;
}

/* msvcrt.dll has it under its C++ name */
typedef int (__cdecl *NewHandler)(size_t);
NewHandler __cdecl _set_new_handler(NewHandler h)
{
#ifdef _WIN64
    static const char name[] = "?_set_new_handler@@YAP6AH_K@ZP6AH0@Z@Z";
#else
    static const char name[] = "?_set_new_handler@@YAP6AHI@ZP6AHI@Z@Z";
#endif
    typedef NewHandler (__cdecl *Fn)(NewHandler);
    Fn f = reinterpret_cast<Fn>(GetProcAddress(GetModuleHandleW(L"msvcrt.dll"), name));
    return f ? f(h) : NULL;
}

char *__cdecl strerror(int);
wchar_t *__cdecl _wcserror(int n)
{
    static wchar_t t[256];
    MultiByteToWideChar(CP_ACP, 0, strerror(n), -1, t, 256);
    return t;
}
}

/* The pictures of the toolbar at another size: each pixel the mean of what it covers (premultiplied colours), between pixels where it covers
   less than one. In place of GDI+, which XP has for programs that ask by a manifest alone (patches/01-winmerge-arm.diff) */
HBITMAP PixpScaledBitmap(int w, int cx, int h, int cy, const RGBQUAD *src)
{
    BITMAPINFO bi = {};
    bi.bmiHeader.biSize = sizeof bi.bmiHeader; bi.bmiHeader.biWidth = cx; bi.bmiHeader.biHeight = -cy;
    bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32;
    void *bits = NULL;
    HBITMAP bmp = CreateDIBSection(NULL, &bi, DIB_RGB_COLORS, &bits, NULL, 0);
    if (!bmp) return NULL;
    const BYTE *s = reinterpret_cast<const BYTE *>(src);
    BYTE *d = static_cast<BYTE *>(bits);
    for (int y = 0; y < cy; ++y)
        for (int x = 0; x < cx; ++x, d += 4) {
            double x0 = (double)x * w / cx, x1 = (double)(x + 1) * w / cx, y0 = (double)y * h / cy, y1 = (double)(y + 1) * h / cy;
            if (x1 - x0 < 1) { double m = (x0 + x1) / 2; x0 = m - .5; x1 = m + .5; }
            if (y1 - y0 < 1) { double m = (y0 + y1) / 2; y0 = m - .5; y1 = m + .5; }
            double sum[4] = {}, all = 0;
            for (int j = y0 < 0 ? 0 : (int)y0; j < h && j < y1; ++j)
                for (int i = x0 < 0 ? 0 : (int)x0; i < w && i < x1; ++i) {
                    double a = (i + 1 < x1 ? i + 1 : x1) - (i > x0 ? i : x0), b = (j + 1 < y1 ? j + 1 : y1) - (j > y0 ? j : y0);
                    const BYTE *p = s + ((size_t)j * w + i) * 4;
                    for (int k = 0; k < 4; ++k) sum[k] += p[k] * a * b;
                    all += a * b;
                }
            for (int k = 0; k < 4; ++k) d[k] = all > 0 ? (BYTE)(sum[k] / all + .5) : 0;
        }
    return bmp;
}
