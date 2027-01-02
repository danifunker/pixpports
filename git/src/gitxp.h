/* gitxp.h: before every file of Git, whose Windows port expects MinGW's headers: those that ../busybox has for the same, and a little more */
#ifndef GITXP_H
#define GITXP_H
#ifndef __ASSEMBLER__
#define option pixp_getopt_option     /* (getopt.h's struct; Git has one of its own) */
#include <xpfix.h>
#undef option
#define _byteswap_ulong __builtin_bswap32
#define _byteswap_uint64 __builtin_bswap64
#define _byteswap_ushort __builtin_bswap16
#undef S_ISBLK
#define FILE_ZERO_DATA_INFORMATION pixp_FILE_ZERO_DATA_INFORMATION
#define PFILE_ZERO_DATA_INFORMATION pixp_PFILE_ZERO_DATA_INFORMATION
#include <winioctl.h>
#undef FILE_ZERO_DATA_INFORMATION
#undef PFILE_ZERO_DATA_INFORMATION
#ifndef _WINNT_H
#define _WINNT_H                /* (xpfix.h has REPARSE_DATA_BUFFER) */
#endif
typedef unsigned short _mode_t;
struct timespec { time_t tv_sec; long tv_nsec; };
#ifndef SCNuMAX
#define SCNuMAX "I64u"
#endif
#ifndef SIGABRT_COMPAT
#define SIGABRT_COMPAT 6
#endif
#define PIPE_REJECT_REMOTE_CLIENTS 0
typedef enum { TokenElevationTypeDefault = 1, TokenElevationTypeFull, TokenElevationTypeLimited } TOKEN_ELEVATION_TYPE;  /* (asking XP for these fails, as is expected) */
#define TokenElevationType ((TOKEN_INFORMATION_CLASS)18)
#define TokenLinkedToken ((TOKEN_INFORMATION_CLASS)19)
typedef int FILE_INFO_BY_HANDLE_CLASS;
static __inline long long pixp_ftello(FILE *f) { fpos_t at; return fgetpos(f, &at) ? -1 : *(long long *)&at; }
#define ftello pixp_ftello
/* functions of later Windows (gitxp.c): each calls the one of Windows if there is one, and fails with ERROR_CALL_NOT_IMPLEMENTED if not */
#ifndef TMPF_TRUETYPE
#define TMPF_TRUETYPE 4
#endif
typedef struct { ULONG cbSize; DWORD nFont; COORD dwFontSize; UINT FontFamily, FontWeight; WCHAR FaceName[32]; } CONSOLE_FONT_INFOEX;
BOOL pixp_GetCurrentConsoleFontEx(HANDLE h, BOOL max, CONSOLE_FONT_INFOEX *f);
#define GetCurrentConsoleFontEx pixp_GetCurrentConsoleFontEx
typedef struct { BOOLEAN DeleteFile; } FILE_DISPOSITION_INFO;
#define FileDispositionInfo 4
BOOL pixp_SetFileInformationByHandle(HANDLE h, int what, void *p, DWORD n);
#define SetFileInformationByHandle pixp_SetFileInformationByHandle
BOOLEAN pixp_CreateSymbolicLinkW(const WCHAR *link, const WCHAR *target, DWORD flags);
#define CreateSymbolicLinkW pixp_CreateSymbolicLinkW
int pixp_has_final_path(void);
DWORD pixp_GetFinalPathNameByHandleW(HANDLE h, WCHAR *out, DWORD n, DWORD flags);
#define GetFinalPathNameByHandleW pixp_GetFinalPathNameByHandleW
typedef void *LPPROC_THREAD_ATTRIBUTE_LIST;
typedef struct { STARTUPINFOW StartupInfo; LPPROC_THREAD_ATTRIBUTE_LIST lpAttributeList; } STARTUPINFOEXW;
#define EXTENDED_STARTUPINFO_PRESENT 0x80000
#define PROC_THREAD_ATTRIBUTE_HANDLE_LIST 0x20002
BOOL pixp_InitializeProcThreadAttributeList(void *l, DWORD n, DWORD flags, SIZE_T *size);
BOOL pixp_UpdateProcThreadAttribute(void *l, DWORD flags, DWORD_PTR what, void *p, SIZE_T n, void *old, SIZE_T *oldn);
void pixp_DeleteProcThreadAttributeList(void *l);
#define InitializeProcThreadAttributeList pixp_InitializeProcThreadAttributeList
#define UpdateProcThreadAttribute pixp_UpdateProcThreadAttribute
#define DeleteProcThreadAttributeList pixp_DeleteProcThreadAttributeList
#endif
/* swprintf of msvcrt.dll has no size (and the size that Git gives would be its format) */
#include <wchar.h>
#define swprintf _snwprintf

#endif
