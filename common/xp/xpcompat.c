/* xpcompat.c: see xpcompat.h */
#include "xpcompat.h"
#include "bcrypt.h"

/* The keyed events of Windows XP: a thread waits on an address until another releases one thread from it; the release
   waits for its thread in turn, so that none is lost. One event serves the process */
LONG NTAPI NtCreateKeyedEvent(HANDLE *h, ACCESS_MASK access, void *attributes, ULONG flags);
LONG NTAPI NtWaitForKeyedEvent(HANDLE h, void *key, BOOLEAN alertable, LARGE_INTEGER *timeout);
LONG NTAPI NtReleaseKeyedEvent(HANDLE h, void *key, BOOLEAN alertable, LARGE_INTEGER *timeout);
#ifndef YieldProcessor
#define YieldProcessor() __asm__ volatile("yield")
#endif
static HANDLE keyed(void)
{
    static void *volatile event;
    HANDLE h = event;
    if (!h) {
        if (NtCreateKeyedEvent(&h, 3, NULL, 0) < 0) { OutputDebugStringA("xpcompat: no keyed event\n"); TerminateProcess(GetCurrentProcess(), 3); }
        if (InterlockedCompareExchangePointer((void **)&event, h, NULL)) { CloseHandle(h); h = event; }
    }
    return h;
}

/* A lock: bit 0 is set while it is held, the rest counts the threads waiting (two each) */
void WINAPI InitializeSRWLock(SRWLOCK *l) { l->pixp_state = 0; }
BOOLEAN WINAPI TryAcquireSRWLockExclusive(SRWLOCK *l)
{
    LONG v = l->pixp_state;
    return !(v & 1) && InterlockedCompareExchange(&l->pixp_state, v | 1, v) == v;
}
void WINAPI AcquireSRWLockExclusive(SRWLOCK *l)
{
    int spin = 0;
    for (;;) {
        LONG v = l->pixp_state;
        if (!(v & 1)) { if (InterlockedCompareExchange(&l->pixp_state, v | 1, v) == v) return; }
        else if (spin < 200) { spin++; YieldProcessor(); }
        else if (InterlockedCompareExchange(&l->pixp_state, v + 2, v) == v) { NtWaitForKeyedEvent(keyed(), (void *)l, FALSE, NULL); spin = 0; }
    }
}
void WINAPI ReleaseSRWLockExclusive(SRWLOCK *l)
{
    for (;;) {
        LONG v = l->pixp_state;
        if (v < 2) { if (InterlockedCompareExchange(&l->pixp_state, 0, v) == v) return; }
        else if (InterlockedCompareExchange(&l->pixp_state, v - 3, v) == v) { NtReleaseKeyedEvent(keyed(), (void *)l, FALSE, NULL); return; }
    }
}

/* A condition variable: the threads waiting, each with an event of its own, in the order they came, in lists for all
   variables under a lock each. A wake takes a thread off its list and sets its event; a thread whose time is up takes
   itself off, or finds that a wake already did. (Not by keyed events: a wait for one with a time limit can report that
   the time is up although a release went to it, 5 of 1000 when the two race, on XP SP1 of both ports) */
typedef struct waiter { struct waiter *next; CONDITION_VARIABLE *c; HANDLE event; int woken; } waiter;
static struct { SRWLOCK lock; waiter *first, **last; } lists[64];
#define LIST(c) (&lists[((UINT_PTR)(c) >> 3 ^ (UINT_PTR)(c) >> 9) & 63])
static void *volatile spare[32];    /* events not in use */
static HANDLE event_get(void)
{
    int i; HANDLE h;
    for (i = 0; i < 32; i++) if (spare[i] && (h = InterlockedExchangePointer((void **)&spare[i], NULL))) return h;
    while (!(h = CreateEventA(NULL, FALSE, FALSE, NULL))) Sleep(10);
    return h;
}
static void event_put(HANDLE h)
{
    int i;
    for (i = 0; i < 32; i++) if (!spare[i] && !InterlockedCompareExchangePointer((void **)&spare[i], h, NULL)) return;
    CloseHandle(h);
}
void WINAPI InitializeConditionVariable(CONDITION_VARIABLE *c) { c->pixp_waiters = 0; }
static void wait_begin(CONDITION_VARIABLE *c, waiter *w)    /* (with the caller's lock held) */
{
    w->next = NULL; w->c = c; w->woken = 0; w->event = event_get();
    AcquireSRWLockExclusive(&LIST(c)->lock);
    if (!LIST(c)->first) LIST(c)->last = &LIST(c)->first;
    *LIST(c)->last = w; LIST(c)->last = &w->next;
    InterlockedIncrement(&c->pixp_waiters);
    ReleaseSRWLockExclusive(&LIST(c)->lock);
}
static BOOL wait_end(CONDITION_VARIABLE *c, waiter *w, DWORD ms)
{
    if (WaitForSingleObject(w->event, ms) != WAIT_OBJECT_0) {
        waiter **p;
        AcquireSRWLockExclusive(&LIST(c)->lock);
        if (!w->woken) {
            for (p = &LIST(c)->first; *p != w; p = &(*p)->next) ;
            if (!(*p = w->next)) LIST(c)->last = p;
            InterlockedDecrement(&c->pixp_waiters);
        }
        ReleaseSRWLockExclusive(&LIST(c)->lock);
        if (!w->woken) { event_put(w->event); return FALSE; }
        WaitForSingleObject(w->event, INFINITE);    /* (set already) */
    }
    event_put(w->event);
    return TRUE;
}
static void wake(CONDITION_VARIABLE *c, int all)
{
    waiter **p, *w;
    MemoryBarrier();
    if (!c->pixp_waiters) return;
    AcquireSRWLockExclusive(&LIST(c)->lock);
    for (p = &LIST(c)->first; (w = *p) != NULL; ) {
        if (w->c != c) { p = &w->next; continue; }
        if (!(*p = w->next)) LIST(c)->last = p;
        InterlockedDecrement(&c->pixp_waiters);
        w->woken = 1; SetEvent(w->event);   /* (under the lock: the thread does not leave before it has it, or its event) */
        if (!all) break;
    }
    ReleaseSRWLockExclusive(&LIST(c)->lock);
}
BOOL WINAPI SleepConditionVariableCS(CONDITION_VARIABLE *c, CRITICAL_SECTION *m, DWORD ms)
{
    waiter w; BOOL woken;
    wait_begin(c, &w); LeaveCriticalSection(m);
    woken = wait_end(c, &w, ms);
    EnterCriticalSection(m);
    if (!woken) SetLastError(ERROR_TIMEOUT);
    return woken;
}
BOOL WINAPI SleepConditionVariableSRW(CONDITION_VARIABLE *c, SRWLOCK *l, DWORD ms, ULONG flags)
{
    waiter w; BOOL woken;
    (void)flags;    /* (no shared locks here) */
    wait_begin(c, &w); ReleaseSRWLockExclusive(l);
    woken = wait_end(c, &w, ms);
    AcquireSRWLockExclusive(l);
    if (!woken) SetLastError(ERROR_TIMEOUT);
    return woken;
}
void WINAPI WakeConditionVariable(CONDITION_VARIABLE *c) { wake(c, 0); }
void WINAPI WakeAllConditionVariable(CONDITION_VARIABLE *c) { wake(c, 1); }
BOOL WINAPI InitializeCriticalSectionEx(CRITICAL_SECTION *m, DWORD spin, DWORD flags) { (void)flags; return InitializeCriticalSectionAndSpinCount(m, spin); }

/* A first time: 0 before it, 1 while a thread is at it, then the context with bit 1 set. The others look again each
   millisecond (what the first does may itself wait for other threads' first times of other things) */
BOOL WINAPI InitOnceBeginInitialize(INIT_ONCE *o, DWORD flags, BOOL *pending, void **context)
{
    (void)flags;
    for (;;) {
        UINT_PTR v = (UINT_PTR)InterlockedCompareExchangePointer((void **)&o->Ptr, (void *)1, NULL);
        if (v == 0) { *pending = TRUE; return TRUE; }
        if (v & 2) { *pending = FALSE; if (context) *context = (void *)(v & ~(UINT_PTR)3); return TRUE; }
        Sleep(1);
    }
}
BOOL WINAPI InitOnceComplete(INIT_ONCE *o, DWORD flags, void *context)
{
    InterlockedExchangePointer((void **)&o->Ptr, flags & 4 ? NULL : (void *)((UINT_PTR)context | 2));   /* (4: INIT_ONCE_INIT_FAILED) */
    return TRUE;
}

ULONGLONG WINAPI GetTickCount64(void)
{
    static volatile LONGLONG freq;
    LARGE_INTEGER f, n;
    if (!freq) { QueryPerformanceFrequency(&f); freq = f.QuadPart; }
    QueryPerformanceCounter(&n);
    return (ULONGLONG)(n.QuadPart / freq * 1000 + n.QuadPart % freq * 1000 / freq);
}
/* (Windows XP names an interface by its number: fe80::1%4) */
unsigned int WSAAPI if_nametoindex(const char *name) { char *e; unsigned long n = strtoul(name, &e, 10); return *e ? 0 : n; }
/* (msvcrt.dll keeps a structure for each thread) */
int gmtime_s(struct tm *out, const time_t *t) { struct tm *r = gmtime(t); if (!r) return 22; *out = *r; return 0; }
int localtime_s(struct tm *out, const time_t *t) { struct tm *r = localtime(t); if (!r) return 22; *out = *r; return 0; }

BOOLEAN WINAPI SystemFunction036(void *buf, ULONG n);  /* RtlGenRandom */
LONG BCryptGenRandom(void *alg, unsigned char *buf, ULONG n, ULONG flags) { (void)alg; (void)flags; return SystemFunction036(buf, n) ? 0 : (LONG)0xC0000001; }

#include <io.h>
#include <share.h>
#include <string.h>
int freopen_s(FILE **out, const char *name, const char *mode, FILE *f) { *out = freopen(name, mode, f); return *out ? 0 : errno; }
int _sopen_s(int *fd, const char *name, int flags, int share, int mode) { *fd = _sopen(name, flags, share, mode); return *fd == -1 ? errno : 0; }
int _fseeki64(FILE *f, long long at, int from)
{
    fpos_t p;
    if (from == SEEK_CUR) { if (fgetpos(f, &p)) return -1; at += p; }
    else if (from == SEEK_END) { fflush(f); at += _filelengthi64(_fileno(f)); }
    if (at < 0) { errno = EINVAL; return -1; }
    p = at;
    return fsetpos(f, &p) ? -1 : 0;
}
int strerror_s(char *out, size_t n, int e)
{
    const char *m = strerror(e);
    if (!n) return EINVAL;
    strncpy(out, m, n - 1); out[n - 1] = 0;
    return 0;
}
int wcsncpy_s(wchar_t *out, size_t n, const wchar_t *in, size_t count)
{
    size_t i;
    if (!out || !n) return EINVAL;
    for (i = 0; i < count && in[i]; i++) {
        if (i + 1 == n) { if (count == _TRUNCATE) break; out[0] = 0; return ERANGE; }
        out[i] = in[i];
    }
    out[i] = 0;
    return 0;
}
int wcscpy_s(wchar_t *out, size_t n, const wchar_t *in) { return wcsncpy_s(out, n, in, n); }
int mbstowcs_s(size_t *did, wchar_t *out, size_t n, const char *in, size_t count)
{
    size_t len = mbstowcs(NULL, in, 0);
    if (did) *did = 0;
    if (len == (size_t)-1) { if (out && n) out[0] = 0; return errno = EILSEQ; }
    if (count != _TRUNCATE && len > count) len = count;
    if (out) {
        if (len >= n) { if (count != _TRUNCATE || !n) { if (n) out[0] = 0; return errno = ERANGE; } len = n - 1; }
        mbstowcs(out, in, len); out[len] = 0;
    }
    if (did) *did = len + 1;
    return 0;
}
int wcstombs_s(size_t *did, char *out, size_t n, const wchar_t *in, size_t count)
{
    size_t len = wcstombs(NULL, in, 0);
    if (did) *did = 0;
    if (len == (size_t)-1) { if (out && n) out[0] = 0; return errno = EILSEQ; }
    if (count != _TRUNCATE && len > count) len = count;
    if (out) {
        if (len >= n) { if (count != _TRUNCATE || !n) { if (n) out[0] = 0; return errno = ERANGE; } len = n - 1; }
        wcstombs(out, in, len); out[len] = 0;
    }
    if (did) *did = len + 1;
    return 0;
}
long long _ftelli64(FILE *f) { fpos_t p; return fgetpos(f, &p) ? -1 : (long long)p; }
int _chsize_s(int fd, long long size)
{
    long long at = _lseeki64(fd, 0, SEEK_CUR);
    int ok = _lseeki64(fd, size, SEEK_SET) == size && SetEndOfFile((HANDLE)_get_osfhandle(fd));
    _lseeki64(fd, at, SEEK_SET);
    return ok ? 0 : errno ? errno : EINVAL;
}
time_t _mkgmtime(struct tm *t)
{
    long long y = t->tm_year + 1900LL + (t->tm_mon >= 0 ? t->tm_mon / 12 : -((11 - t->tm_mon) / 12)), m = ((t->tm_mon % 12) + 12) % 12 + 1, era, d, s;
    y -= m <= 2; era = (y >= 0 ? y : y - 399) / 400;
    d = era * 146097 + (y - era * 400) * 365 + (y - era * 400) / 4 - (y - era * 400) / 100 + (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + t->tm_mday - 1 - 719468;
    s = ((d * 24 + t->tm_hour) * 60 + t->tm_min) * 60 + t->tm_sec;
    return (time_t)s == s ? (time_t)s : (time_t)-1;
}
size_t strnlen(const char *s, size_t n) { const char *e = memchr(s, 0, n); return e ? (size_t)(e - s) : n; }
