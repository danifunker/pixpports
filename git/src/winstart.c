/* winstart.c: PuTTY's tools with windows: from the start-up of ruststdwinnt4, which knows main, to WinMain; and C names that XP's msvcrt.dll has not */
#include <windows.h>
void mainCRTStartup(void);
void WinMainCRTStartup(void) { mainCRTStartup(); }
int main(int argc, char **argv)
{
    STARTUPINFOA si;
    char *c = GetCommandLineA(), q = 0;
    for (; *c && (q || (*c != ' ' && *c != '\t')); c++) if (*c == '"') q = !q;
    while (*c == ' ' || *c == '\t') c++;
    si.cb = sizeof si; GetStartupInfoA(&si);
    return WinMain(GetModuleHandleA(NULL), NULL, c, si.dwFlags & STARTF_USESHOWWINDOW ? si.wShowWindow : SW_SHOWDEFAULT);
}
