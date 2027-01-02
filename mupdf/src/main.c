/* main.c: the C start-up calls main; the program has WinMain */
#include <windows.h>
int main(void) { return WinMain(GetModuleHandleA(NULL), NULL, GetCommandLineA(), SW_SHOWDEFAULT); }
