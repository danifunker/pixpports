/* compat.cpp: what 7-Zip 26.07 asks for and the SDK of PiXPSP1 has not */

/* interface ids of later Windows, asked for at run time (XP answers E_NOINTERFACE, and 7-Zip does without: progress on
   the task bar, the menu of Windows 11) */
#include <initguid.h>
DEFINE_GUID(IID_ITaskbarList3, 0xea1afb91, 0x9e28, 0x4b86, 0x90, 0xe9, 0x9e, 0x9f, 0x8a, 0x5e, 0xef, 0xaf);
DEFINE_GUID(IID_IExplorerCommand, 0xa08ce4d0, 0xfa25, 0x44ab, 0xb5, 0x7c, 0xc7, 0xb1, 0xc3, 0x23, 0xe0, 0xb9);
DEFINE_GUID(IID_IEnumExplorerCommand, 0xa88826f8, 0x186f, 0x4987, 0xaa, 0xde, 0xea, 0x0c, 0xef, 0x8f, 0xbf, 0xe8);

#ifdef _M_ARM
/* the compiler's helper that copies an array of objects, destroying what was made when a copy throws
   (??__C: "eh vector copy constructor iterator"; build-in.sh gives the linker this function for that name) */
extern "C" void pixp_vec_copy(void *d, void *s, unsigned size, unsigned n, void (__cdecl *copy)(void *, void *), void (__cdecl *destroy)(void *))
{
    unsigned i = 0;
    try { for (; i < n; i++) copy((char *)d + i * size, (char *)s + i * size); }
    catch (...) { while (i--) destroy((char *)d + i * size); throw; }
}
#endif
