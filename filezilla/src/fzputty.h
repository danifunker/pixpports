/* fzputty.h: in front of every file of fzsftp and fzputtygen */
#ifndef PIXP_FZPUTTY_H
#define PIXP_FZPUTTY_H
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
/* functions of later Windows, which PuTTY looks up as it runs: only so that it knows their types */
BOOL WINAPI GetNamedPipeClientProcessId(HANDLE, PULONG);
const char *WSAAPI inet_ntop(int, const void *, char *, size_t);
#endif
