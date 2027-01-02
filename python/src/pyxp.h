/* pyxp.h: what Python 3.9 takes from Windows Vista and later, or from Microsoft's Universal C Run-time, for Windows
   XP SP1 and its msvcrt.dll (included first in every file; pyxp.c has the functions) */
#ifndef PIXP_PYXP_H
#define PIXP_PYXP_H
#include <xpcompat.h>
#include <math99.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <io.h>
#include <limits.h>
#include <malloc.h>
#include <iphlpapi.h>
typedef int errno_t;
/* (nt4c99.h translates %zd, %lld and the like for printf and its family, but not for these, which msvcrt.dll would take as they are) */
#undef _snprintf
#undef _vsnprintf
#define _snprintf snprintf
#define _vsnprintf vsnprintf
#define wcsnlen wcsnlen_s
#ifndef RSIZE_MAX
#define RSIZE_MAX (((size_t)-1) >> 1)
#endif
int wcscat_s(wchar_t *out, size_t n, const wchar_t *in);
int wcsncat_s(wchar_t *out, size_t n, const wchar_t *in, size_t count);
size_t wcsnlen_s(const wchar_t *s, size_t n);
wchar_t *wcstok_s(wchar_t *s, const wchar_t *sep, wchar_t **at);
int memcpy_s(void *out, size_t n, const void *in, size_t count);
size_t fread_s(void *out, size_t n, size_t size, size_t count, FILE *f);
int _snwprintf_s(wchar_t *out, size_t n, size_t count, const wchar_t *fmt, ...);
int _vsnwprintf_s(wchar_t *out, size_t n, size_t count, const wchar_t *fmt, va_list a);
int swprintf_s(wchar_t *out, size_t n, const wchar_t *fmt, ...);
int sprintf_s(char *out, size_t n, const char *fmt, ...);
int rand_s(unsigned *out);
int vfwprintf_s(FILE *f, const wchar_t *fmt, va_list a);
int _wfopen_s(FILE **out, const wchar_t *name, const wchar_t *mode);
int _wputenv_s(const wchar_t *name, const wchar_t *value);
int _wdupenv_s(wchar_t **out, size_t *n, const wchar_t *name);
/* (msvcrt.dll has no handler of invalid parameters to set) */
typedef void (*_invalid_parameter_handler)(const wchar_t *, const wchar_t *, const wchar_t *, unsigned, uintptr_t);
static __inline _invalid_parameter_handler _set_thread_local_invalid_parameter_handler(_invalid_parameter_handler h) { (void)h; return 0; }

#ifndef LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR
#define LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR    0x00000100
#define LOAD_LIBRARY_SEARCH_APPLICATION_DIR 0x00000200
#define LOAD_LIBRARY_SEARCH_USER_DIRS       0x00000400
#define LOAD_LIBRARY_SEARCH_SYSTEM32        0x00000800
#define LOAD_LIBRARY_SEARCH_DEFAULT_DIRS    0x00001000
#endif
#ifndef IO_REPARSE_TAG_SYMLINK
#define IO_REPARSE_TAG_SYMLINK 0xA000000CL
#endif
#ifndef SYMBOLIC_LINK_FLAG_ALLOW_UNPRIVILEGED_CREATE
#define SYMBOLIC_LINK_FLAG_ALLOW_UNPRIVILEGED_CREATE 2
#endif
#ifndef WC_ERR_INVALID_CHARS
#define WC_ERR_INVALID_CHARS 0x80
#endif
#ifndef ALL_PROCESSOR_GROUPS
#define ALL_PROCESSOR_GROUPS 0xffff
#endif
DWORD WINAPI GetActiveProcessorCount(WORD group);

/* (clang has the C11 atomics; the _Interlocked forms with a memory order are not in XP's headers) */
#define HAVE_BUILTIN_ATOMIC 1
#define _WRITE_ABORT_MSG 1
#define _CALL_REPORTFAULT 2
static __inline unsigned _set_abort_behavior(unsigned flags, unsigned mask) { (void)flags; return mask; }
double nextafter(double x, double y);
#ifndef signbit
#define signbit(x) __builtin_signbit(x)
#endif
#ifndef C3_HIGHSURROGATE
#define C3_HIGHSURROGATE 0x0800
#define C3_LOWSURROGATE 0x1000
#endif
#ifndef FILE_ATTRIBUTE_VIRTUAL
#define FILE_ATTRIBUTE_VIRTUAL 0x10000
#endif
#ifndef FILE_ATTRIBUTE_INTEGRITY_STREAM
#define FILE_ATTRIBUTE_INTEGRITY_STREAM 0x8000
#endif
#ifndef FILE_ATTRIBUTE_NO_SCRUB_DATA
#define FILE_ATTRIBUTE_NO_SCRUB_DATA 0x20000
#endif
#define VOLUME_NAME_DOS 0
#ifndef FILE_MAP_EXECUTE
#define FILE_MAP_EXECUTE 0x0020
#endif
#ifndef SEC_LARGE_PAGES
#define SEC_LARGE_PAGES 0x80000000
#endif
#ifndef SEC_WRITECOMBINE
#define SEC_WRITECOMBINE 0x40000000
#endif
#ifndef _MAX_ENV
#define _MAX_ENV 32767
#endif
#include <winioctl.h>
#ifndef FSCTL_GET_REPARSE_POINT
#define FSCTL_GET_REPARSE_POINT CTL_CODE(FILE_DEVICE_FILE_SYSTEM, 42, METHOD_BUFFERED, FILE_ANY_ACCESS)
#endif

/* the system's sockets */
const char *WSAAPI pixp_inet_ntop(int af, const void *in, char *out, size_t n);
int WSAAPI pixp_inet_pton(int af, const char *in, void *out);
#define inet_ntop pixp_inet_ntop
#define inet_pton pixp_inet_pton
int WSAAPI pixp_getaddrinfo(const char *host, const char *port, const struct addrinfo *hints, struct addrinfo **out);
#define getaddrinfo pixp_getaddrinfo
#ifndef IF_NAMESIZE
#define IF_NAMESIZE 256
#endif
#ifndef NDIS_IF_MAX_STRING_SIZE
#define NDIS_IF_MAX_STRING_SIZE 256
#endif
/* (of MIB_IF_ROW2 the one member Python reads besides its index; the "LUID" here is the index) */
typedef ULONG NET_IFINDEX;
typedef struct { ULONG InterfaceIndex; ULONG InterfaceLuid; } MIB_IF_ROW2, *PMIB_IF_ROW2;
typedef struct { ULONG NumEntries; MIB_IF_ROW2 Table[1]; } MIB_IF_TABLE2, *PMIB_IF_TABLE2;
#define MibIfTableRaw 1
DWORD WINAPI GetIfTable2Ex(int level, MIB_IF_TABLE2 **out);
void WINAPI FreeMibTable(void *t);
DWORD WINAPI ConvertInterfaceLuidToNameW(const ULONG *luid, wchar_t *out, size_t n);
char *WSAAPI if_indextoname(unsigned index, char *name);
unsigned int WSAAPI pixp_if_nametoindex(const char *name);
#define if_nametoindex pixp_if_nametoindex
#ifdef PIXP_OLE          /* (what the full windows.h has) */
#include <ole2.h>
#include <oleauto.h>
#include <olectl.h>
static const IID pixp_IID_ISupportErrorInfo = {0xDF0B3D60, 0x548F, 0x101B, {0x8E, 0x65, 0x08, 0x00, 0x2B, 0x2B, 0xD1, 0x19}};
#define IID_ISupportErrorInfo pixp_IID_ISupportErrorInfo
#endif
#ifdef PIXP_CRYPT
#include <wincrypt.h>
#endif
/* (numbers that newer SDKs have as an enum, and socketmodule.c defines as themselves) */
#undef IPPROTO_RAW
#undef IPPROTO_MAX
#undef IPPROTO_ICMP
#undef IPPROTO_IGMP
#undef IPPROTO_GGP
#undef IPPROTO_TCP
#undef IPPROTO_PUP
#undef IPPROTO_UDP
#undef IPPROTO_IDP
#undef IPPROTO_ND
#undef IPPROTO_HOPOPTS
#undef IPPROTO_IPV4
#undef IPPROTO_IPV6
#undef IPPROTO_ROUTING
#undef IPPROTO_FRAGMENT
#undef IPPROTO_ESP
#undef IPPROTO_AH
#undef IPPROTO_ICMPV6
#undef IPPROTO_NONE
#undef IPPROTO_DSTOPTS
#undef IPPROTO_EGP
#undef IPPROTO_PIM
#undef IPPROTO_ICLFXBM
#undef IPPROTO_ST
#undef IPPROTO_CBT
#undef IPPROTO_IGP
#undef IPPROTO_RDP
#undef IPPROTO_PGM
#undef IPPROTO_L2TP
#undef IPPROTO_SCTP
enum { IPPROTO_ICMP = 1, IPPROTO_IGMP = 2, IPPROTO_GGP = 3, IPPROTO_TCP = 6, IPPROTO_PUP = 12, IPPROTO_UDP = 17, IPPROTO_IDP = 22, IPPROTO_ND = 77, IPPROTO_HOPOPTS = 0, IPPROTO_IPV4 = 4, IPPROTO_IPV6 = 41, IPPROTO_ROUTING = 43, IPPROTO_FRAGMENT = 44, IPPROTO_ESP = 50, IPPROTO_AH = 51, IPPROTO_ICMPV6 = 58, IPPROTO_NONE = 59, IPPROTO_DSTOPTS = 60, IPPROTO_EGP = 8, IPPROTO_PIM = 103, IPPROTO_ICLFXBM = 78, IPPROTO_ST = 5, IPPROTO_CBT = 7, IPPROTO_IGP = 9, IPPROTO_RDP = 27, IPPROTO_PGM = 113, IPPROTO_L2TP = 115, IPPROTO_SCTP = 132, IPPROTO_RAW = 255, IPPROTO_MAX = 256 };

/* compiler functions of Microsoft's that XP's headers have not */
#define _byteswap_ushort(x) __builtin_bswap16(x)
#define _byteswap_ulong(x) __builtin_bswap32(x)
#define _byteswap_uint64(x) __builtin_bswap64(x)
#define _malloca malloc
#define _freea free
#undef InterlockedOr
#undef InterlockedAdd64
#undef InterlockedAnd64
#undef InterlockedOr64
#undef InterlockedExchange64
#define InterlockedOr(p, v) __atomic_fetch_or(p, v, __ATOMIC_SEQ_CST)
#define InterlockedAdd64(p, v) __atomic_add_fetch(p, v, __ATOMIC_SEQ_CST)
#define InterlockedAnd64(p, v) __atomic_fetch_and(p, v, __ATOMIC_SEQ_CST)
#define InterlockedOr64(p, v) __atomic_fetch_or(p, v, __ATOMIC_SEQ_CST)
#define InterlockedExchange64(p, v) __atomic_exchange_n(p, v, __ATOMIC_SEQ_CST)
/* (PiXPSP1's msvcrt is wrong for the tiniest numbers, the sign of a zero and the largest exponents: pyxp.c) */
#include <math.h>
double pyxp_acos(double), pyxp_asin(double), pyxp_atan2(double, double), pyxp_ldexp(double, int);
#define acos pyxp_acos
#define asin pyxp_asin
#define atan2 pyxp_atan2
#define ldexp pyxp_ldexp
#endif
