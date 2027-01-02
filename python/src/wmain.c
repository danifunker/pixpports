/* wmain.c: the start of python.exe (wmain) and of pythonw.exe (wWinMain, with PIXP_WINMAIN), from the main that
   nt4-gcc's programs start with */
#include <windows.h>
#include <stdlib.h>
int __cdecl __wgetmainargs(int *argc, wchar_t ***argv, wchar_t ***env, int glob, int *start);
#ifdef PIXP_WINMAIN
int WINAPI wWinMain(HINSTANCE h, HINSTANCE prev, wchar_t *cmd, int show);
#else
int wmain(int argc, wchar_t **argv);
#endif
int main(void)
{
    int argc = 0, mode = 0; wchar_t **argv = 0, **env = 0;
    __wgetmainargs(&argc, &argv, &env, 0, &mode);
#ifdef PIXP_WINMAIN
    return wWinMain(GetModuleHandleW(0), 0, GetCommandLineW(), SW_SHOWDEFAULT);
#else
    return wmain(argc, argv);
#endif
}
