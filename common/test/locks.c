/* locks.c: a check of common/xp/xpcompat.c's locks, condition variables and first times: a counter under a lock, a queue
   between threads, waits that time out while wakes arrive, and all threads woken at once */
#include <stdio.h>
#include <stdlib.h>
#include <process.h>
#include "../xp/xpcompat.h"
#define T 8
static SRWLOCK l; static CONDITION_VARIABLE c, c2; static CRITICAL_SECTION m; static CONDITION_VARIABLE mc;
static long count, queued, got, timeouts, gen, firsts; static INIT_ONCE once; static HANDLE th[T];
static unsigned __stdcall adder(void *a) { int i; for (i = 0; i < 20000; i++) { AcquireSRWLockExclusive(&l); count++; ReleaseSRWLockExclusive(&l); } return 0; }
static unsigned __stdcall queue_srw(void *a)
{
    int i, me = (int)(INT_PTR)a;
    for (i = 0; i < 2000; i++) {
        AcquireSRWLockExclusive(&l);
        if (me & 1) { queued++; WakeConditionVariable(&c); }
        else { while (!queued) SleepConditionVariableSRW(&c, &l, INFINITE, 0); queued--; got++; }
        ReleaseSRWLockExclusive(&l);
    }
    return 0;
}
static unsigned __stdcall queue_cs(void *a)     /* the same with waits that time out */
{
    int i, me = (int)(INT_PTR)a;
    for (i = 0; i < 300; i++) {
        if (me & 1) { if (i % 16 == 0) Sleep(1); EnterCriticalSection(&m); queued++; LeaveCriticalSection(&m); WakeConditionVariable(&mc); }
        else { EnterCriticalSection(&m); while (!queued) if (!SleepConditionVariableCS(&mc, &m, 1)) timeouts++; queued--; got++; LeaveCriticalSection(&m); }
    }
    return 0;
}
static unsigned __stdcall all(void *a)
{
    int i;
    for (i = 0; i < 500; i++) {     /* a barrier */
        long g; AcquireSRWLockExclusive(&l); g = gen;
        if (++count == T) { count = 0; gen++; WakeAllConditionVariable(&c2); } else while (g == gen) SleepConditionVariableSRW(&c2, &l, INFINITE, 0);
        ReleaseSRWLockExclusive(&l);
    }
    return 0;
}
static unsigned __stdcall first(void *a) { BOOL p; InitOnceBeginInitialize(&once, 0, &p, NULL); if (p) { Sleep(20); firsts++; InitOnceComplete(&once, 0, NULL); } return firsts != 1; }
static int run(const char *name, unsigned (__stdcall *f)(void *))
{
    int i; DWORD t = GetTickCount();
    for (i = 0; i < T; i++) th[i] = (HANDLE)_beginthreadex(NULL, 0, f, (void *)(INT_PTR)i, 0, NULL);
    if (WaitForMultipleObjects(T, th, TRUE, 15000) != WAIT_OBJECT_0) { printf("FAIL %s: threads hang (count %ld queued %ld got %ld)\n", name, count, queued, got); fflush(stdout); return 1; }
    printf("%s: %lu ms, ", name, GetTickCount() - t); return 0;
}
int main(void)
{
    int bad = 0; InitializeCriticalSection(&m);
    if (run("lock", adder)) return 1; printf("%ld\n", count); bad |= count != T * 20000; count = 0;
    if (run("queue", queue_srw)) return 1; printf("%ld\n", got); bad |= got != T / 2 * 2000 || queued; got = 0;
    if (run("timed queue", queue_cs)) return 1; printf("%ld, %ld timeouts\n", got, timeouts); bad |= got != T / 2 * 300 || queued;
    if (run("all", all)) return 1; printf("%ld\n", gen); bad |= gen != 500;
    if (run("first", first)) return 1; printf("%ld\n", firsts); bad |= firsts != 1;
    puts(bad ? "FAIL" : "PASS"); return bad;
}
