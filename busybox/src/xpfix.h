/* xpfix.h: first in every file of BusyBox, whose Windows port expects MinGW's headers */
#if !defined(PIXP_BB_XPFIX_H) && !defined(__ASSEMBLER__)
#define PIXP_BB_XPFIX_H
typedef long _off_t;        /* (off_t of 64 bits, as MinGW's with _FILE_OFFSET_BITS=64) */
typedef long long off_t, off64_t;
#define _OFF_T_DEFINED
#include <nt4c99.h>
#include <limits.h>
#include <stdint.h>
#include <stddef.h>
#include <signal.h>
#include <sys/types.h>
typedef unsigned short mode_t;
typedef int pid_t;          /* (MinGW's is of 64 bits on 64-bit Windows; the numbers fit) */
typedef int sigset_t;
typedef long NTSTATUS;
#ifndef PATH_MAX
#define PATH_MAX 260
#endif
#define PIXP_NO_TIMESPEC
#include <math99.h>
#include <xpcompat.h>
#include <shellapi.h>
#include <mswsock.h>
#include <io.h>
#include <direct.h>
#include <process.h>
#include <fcntl.h>
#include <sys/stat.h>
#define S_IRUSR 0400
#define S_IWUSR 0200
#define S_IXUSR 0100
#define S_IRWXU 0700
#define S_ISDIR(m) (((m) & 0xF000) == 0x4000)
#define S_ISREG(m) (((m) & 0xF000) == 0x8000)
#define S_ISCHR(m) (((m) & 0xF000) == 0x2000)
#define S_ISFIFO(m) (((m) & 0xF000) == 0x1000)
#ifndef F_OK
#define F_OK 0
#define X_OK 1
#define W_OK 2
#define R_OK 4
#endif
#include <getopt.h>
#define ELOOP 114
#define IO_REPARSE_TAG_SYMLINK 0xA000000CL
#ifndef IO_REPARSE_TAG_MOUNT_POINT
#define IO_REPARSE_TAG_MOUNT_POINT 0xA0000003L
#endif
#define PROCESS_QUERY_LIMITED_INFORMATION 0x1000     /* (Windows Vista's; busybox tries again without it) */
typedef struct {
    ULONG ReparseTag; USHORT ReparseDataLength, Reserved;
    union {
        struct { USHORT SubstituteNameOffset, SubstituteNameLength, PrintNameOffset, PrintNameLength; ULONG Flags; WCHAR PathBuffer[1]; } SymbolicLinkReparseBuffer;
        struct { USHORT SubstituteNameOffset, SubstituteNameLength, PrintNameOffset, PrintNameLength; WCHAR PathBuffer[1]; } MountPointReparseBuffer;
        struct { UCHAR DataBuffer[1]; } GenericReparseBuffer;
    };
} REPARSE_DATA_BUFFER;
#ifndef FSCTL_SET_ZERO_DATA
#define FSCTL_SET_SPARSE 0x900C4
#define FSCTL_SET_ZERO_DATA 0x980C8
#endif
typedef struct { LARGE_INTEGER FileOffset, BeyondFinalZero; } FILE_ZERO_DATA_INFORMATION;
#define PREPARSE_DATA_BUFFER REPARSE_DATA_BUFFER *
#define REPARSE_DATA_BUFFER_HEADER_SIZE FIELD_OFFSET(REPARSE_DATA_BUFFER, GenericReparseBuffer)
#define FSCTL_SET_REPARSE_POINT 0x900A4
#define FSCTL_GET_REPARSE_POINT 0x900A8
#define FILE_NAME_NORMALIZED 0
#define VOLUME_NAME_DOS 0
#define S_IFBLK 0x3000
#define S_IFIFO 0x1000
#define SSIZE_MAX ((ssize_t)(~(size_t)0 >> 1))
#define O_ACCMODE 3
#define IPPROTO_ICMPV6 58
typedef struct { DWORD TokenIsElevated; } TOKEN_ELEVATION;      /* (Windows Vista's: asking XP for it fails, as is expected) */
#define TokenElevation ((TOKEN_INFORMATION_CLASS)20)
#define LOAD_LIBRARY_SEARCH_SYSTEM32 0x800
#include <psapi.h>
#define PERFORMANCE_INFORMATION PERFORMACE_INFORMATION
#define PPERFORMANCE_INFORMATION PPERFORMACE_INFORMATION
#define __MSABI_LONG(x) x##L
#define S_ISBLK(m) 0
#define RtlGenRandom SystemFunction036
#define _getc_nolock getc
#define strcasecmp _stricmp
#define strncasecmp _strnicmp
int ffs(int i), usleep(unsigned us), ftruncate(int fd, off_t size), vasprintf(char **out, const char *fmt, va_list ap);
char *strtok_r(char *s, const char *sep, char **save), *dirname(char *path);
void *alloca(size_t n), *mempcpy(void *to, const void *from, size_t n);      /* (the compiler's own; the other in the library) */
void *alloca_is_bad_you_should_never_use_it(size_t n);                       /* (in code that is not reached) */
struct timeval; int gettimeofday(struct timeval *tv, void *tz);
BOOLEAN NTAPI SystemFunction036(void *buf, ULONG n);
#endif
