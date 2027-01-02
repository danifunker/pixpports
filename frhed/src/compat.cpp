/* compat.cpp: what the headers of the compiler turn C library calls into, and msvcrt.dll has under other names */
#include <windows.h>
#include <io.h>
#include <errno.h>
#include <stdlib.h>
static FARPROC crt(const char *n) { return GetProcAddress(GetModuleHandleW(L"msvcrt.dll"), n); }
extern "C" {
errno_t __cdecl _wsopen_dispatch(const wchar_t *path, int flags, int share, int mode, int *fd, int)
{
    typedef int (__cdecl *Fn)(const wchar_t *, int, int, ...);
    static Fn f = reinterpret_cast<Fn>(crt("_wsopen"));
    *fd = f(path, flags, share, mode);
    return *fd == -1 ? errno : 0;
}
static void narrow(_wfinddata64i32_t *d, const _wfinddata64_t &s)
{
    d->attrib = s.attrib; d->time_create = s.time_create; d->time_access = s.time_access; d->time_write = s.time_write;
    d->size = static_cast<_fsize_t>(s.size); wcscpy_s(d->name, s.name);
}
intptr_t __cdecl _wfindfirst64i32(const wchar_t *spec, _wfinddata64i32_t *d)
{
    typedef intptr_t (__cdecl *Fn)(const wchar_t *, _wfinddata64_t *);
    static Fn f = reinterpret_cast<Fn>(crt("_wfindfirst64"));
    _wfinddata64_t s; intptr_t h = f(spec, &s);
    if (h != -1) narrow(d, s);
    return h;
}
int __cdecl _wfindnext64i32(intptr_t h, _wfinddata64i32_t *d)
{
    typedef int (__cdecl *Fn)(intptr_t, _wfinddata64_t *);
    static Fn f = reinterpret_cast<Fn>(crt("_wfindnext64"));
    _wfinddata64_t s; int r = f(h, &s);
    if (r != -1) narrow(d, s);
    return r;
}
}
