/* xpcompat.h: what today's C libraries take from Windows Vista and later, or from a newer C run-time, for Windows XP
   SP1 (included first in every file; xpcompat.c has the functions) */
#ifndef PIXP_XPCOMPAT_H
#define PIXP_XPCOMPAT_H
#include <nt4c99.h>
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <time.h>

#ifndef IPV6_V6ONLY
#define IPV6_V6ONLY 27
#endif
typedef USHORT ADDRESS_FAMILY;

#ifndef MemoryBarrier
#define MemoryBarrier() __sync_synchronize()
#endif

/* (both start as zero, and have nothing to free) */
typedef struct { volatile LONG pixp_state; } SRWLOCK, *PSRWLOCK;
typedef struct { volatile LONG pixp_waiters; } CONDITION_VARIABLE, *PCONDITION_VARIABLE;
#define SRWLOCK_INIT {0}
#define CONDITION_VARIABLE_INIT {0}
void WINAPI InitializeSRWLock(SRWLOCK *l);
void WINAPI AcquireSRWLockExclusive(SRWLOCK *l);
BOOLEAN WINAPI TryAcquireSRWLockExclusive(SRWLOCK *l);
void WINAPI ReleaseSRWLockExclusive(SRWLOCK *l);
void WINAPI InitializeConditionVariable(CONDITION_VARIABLE *c);
BOOL WINAPI SleepConditionVariableCS(CONDITION_VARIABLE *c, CRITICAL_SECTION *m, DWORD ms);
BOOL WINAPI SleepConditionVariableSRW(CONDITION_VARIABLE *c, SRWLOCK *l, DWORD ms, ULONG flags);
void WINAPI WakeConditionVariable(CONDITION_VARIABLE *c);
void WINAPI WakeAllConditionVariable(CONDITION_VARIABLE *c);
BOOL WINAPI InitializeCriticalSectionEx(CRITICAL_SECTION *m, DWORD spin, DWORD flags);
typedef struct { void *volatile Ptr; } INIT_ONCE, *PINIT_ONCE;
#define INIT_ONCE_STATIC_INIT {0}
BOOL WINAPI InitOnceBeginInitialize(INIT_ONCE *o, DWORD flags, BOOL *pending, void **context);
BOOL WINAPI InitOnceComplete(INIT_ONCE *o, DWORD flags, void *context);

ULONGLONG WINAPI GetTickCount64(void);
unsigned int WSAAPI if_nametoindex(const char *name);
int gmtime_s(struct tm *out, const time_t *t);
int localtime_s(struct tm *out, const time_t *t);
/* (the _s functions of newer C run-times: as much of each as the callers here use) */
#include <stdlib.h>
#include <errno.h>
#include <wchar.h>
#ifndef _TRUNCATE
#define _TRUNCATE ((size_t)-1)
#endif
int freopen_s(FILE **out, const char *name, const char *mode, FILE *f);
int _fseeki64(FILE *f, long long at, int from);
int _sopen_s(int *fd, const char *name, int flags, int share, int mode);
int strerror_s(char *out, size_t n, int e);
int wcscpy_s(wchar_t *out, size_t n, const wchar_t *in);
int wcsncpy_s(wchar_t *out, size_t n, const wchar_t *in, size_t count);
int mbstowcs_s(size_t *did, wchar_t *out, size_t n, const char *in, size_t count);
int wcstombs_s(size_t *did, char *out, size_t n, const wchar_t *in, size_t count);
long long _ftelli64(FILE *f);
int _chsize_s(int fd, long long size);
time_t _mkgmtime(struct tm *t);
size_t strnlen(const char *s, size_t n);
#endif
