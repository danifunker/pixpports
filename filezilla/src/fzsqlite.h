/* fzsqlite.h: before sqlite3.c: what XP has not: GetTickCount64 (for waiting only here) and the small locks, by one that waits in turns */
#include <windows.h>
static ULONGLONG WINAPI fz_ticks(void) { return GetTickCount(); }
#define GetTickCount64 fz_ticks
static void WINAPI fz_init(PSRWLOCK l) { l->Ptr = NULL; }
static BOOLEAN WINAPI fz_try(PSRWLOCK l) { return InterlockedCompareExchangePointer(&l->Ptr, (void *)1, NULL) == NULL; }
static void WINAPI fz_lock(PSRWLOCK l) { int n; for (n = 0; !fz_try(l); n++) Sleep(n > 50); }
static void WINAPI fz_unlock(PSRWLOCK l) { InterlockedExchangePointer(&l->Ptr, NULL); }
#define InitializeSRWLock fz_init
#define TryAcquireSRWLockExclusive fz_try
#define AcquireSRWLockExclusive fz_lock
#define ReleaseSRWLockExclusive fz_unlock
