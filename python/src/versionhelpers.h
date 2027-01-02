/* versionhelpers.h: the newer SDKs' tests of the running Windows, as far as Python asks */
#pragma once
static __inline BOOL IsWindowsVersionOrGreater(WORD major, WORD minor, WORD sp)
{
    OSVERSIONINFOEXW v; DWORDLONG m = 0; ZeroMemory(&v, sizeof v); v.dwOSVersionInfoSize = sizeof v;
    v.dwMajorVersion = major; v.dwMinorVersion = minor; v.wServicePackMajor = sp;
    m = VerSetConditionMask(VerSetConditionMask(VerSetConditionMask(0, VER_MAJORVERSION, VER_GREATER_EQUAL), VER_MINORVERSION, VER_GREATER_EQUAL), VER_SERVICEPACKMAJOR, VER_GREATER_EQUAL);
    return VerifyVersionInfoW(&v, VER_MAJORVERSION | VER_MINORVERSION | VER_SERVICEPACKMAJOR, m);
}
#define IsWindows7SP1OrGreater() IsWindowsVersionOrGreater(6, 1, 1)
#define IsWindows8OrGreater() IsWindowsVersionOrGreater(6, 2, 0)
