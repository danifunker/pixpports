/* before each source of the libraries of FileZilla: nothing of a Windows newer than XP */
#ifndef FZLIBS_H
#define FZLIBS_H
#undef _WIN32_WINNT
#define _WIN32_WINNT 0x0502
#undef WINVER
#define WINVER 0x0502
#if !defined(_SSIZE_T_DEFINED) && !defined(__ASSEMBLER__)
#define _SSIZE_T_DEFINED
#ifdef _WIN64
typedef long long ssize_t;
#else
typedef int ssize_t;
#endif
#endif
#endif
