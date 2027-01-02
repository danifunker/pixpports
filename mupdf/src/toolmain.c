/* toolmain.c: the C start-up calls main; mutool has wmain */
#include <windows.h>
#include <shellapi.h>
int wmain(int argc, wchar_t **argv);
int main(void) { int n; wchar_t **v = CommandLineToArgvW(GetCommandLineW(), &n); return v ? wmain(n, v) : 1; }
