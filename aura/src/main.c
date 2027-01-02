/* main.c: the library of ruststdwinnt4 starts at main; Aura, a program with windows, at WinMain with the rest of its command line */
#include <windows.h>
int main(void)
{
    STARTUPINFOA si; char *p = GetCommandLineA();
    if (*p == '"') { p++; while (*p && *p != '"') p++; if (*p) p++; } else while ((unsigned char)*p > ' ') p++;
    while (*p && (unsigned char)*p <= ' ') p++;
    memset(&si, 0, sizeof si); si.cb = sizeof si; GetStartupInfoA(&si);
    return WinMain(GetModuleHandleA(NULL), NULL, p, si.dwFlags & STARTF_USESHOWWINDOW ? si.wShowWindow : SW_SHOWDEFAULT);
}
