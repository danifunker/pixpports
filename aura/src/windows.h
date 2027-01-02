/* windows.h: Windows XP's, without the name "small" (rpcndr.h), which Aura uses */
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include_next <windows.h>
#include <ole2.h>
#include <commdlg.h>
#undef small
