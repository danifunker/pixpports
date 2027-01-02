/* dllmain.c: the start of each DLL (Python's own and the extension modules): its DllMain, if it has one. The C
   run-time is msvcrt.dll, which starts itself. main is for the linker alone: nt4-gcc always links a program's start. */
#include <windows.h>
BOOL WINAPI pixp_no_dllmain(HINSTANCE h, DWORD why, void *r) { (void)h; (void)why; (void)r; return TRUE; }
BOOL WINAPI DllMain(HINSTANCE h, DWORD why, void *r);
#pragma comment(linker, "/alternatename:DllMain=pixp_no_dllmain")
BOOL WINAPI _DllMainCRTStartup(HINSTANCE h, DWORD why, void *r) { return DllMain(h, why, r); }
int main(void) { return 0; }
