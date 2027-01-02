/* testlib.c: functions of POSIX for Aura's tests (src/testfix.h) */
#include <windows.h>
#include <direct.h>
int clock_gettime(int which, struct timespec *t)
{
    LARGE_INTEGER n, f; FILETIME a, b, k, u; long long v;
    if (which == 1) { QueryPerformanceCounter(&n); QueryPerformanceFrequency(&f); t->tv_sec = (time_t)(n.QuadPart / f.QuadPart); t->tv_nsec = (long)(n.QuadPart % f.QuadPart * 1000000000 / f.QuadPart); return 0; }
    if (which == 2) { GetProcessTimes(GetCurrentProcess(), &a, &b, &k, &u); v = (((long long)k.dwHighDateTime << 32) + k.dwLowDateTime) + (((long long)u.dwHighDateTime << 32) + u.dwLowDateTime); }
    else { GetSystemTimeAsFileTime(&a); v = (((long long)a.dwHighDateTime << 32) + a.dwLowDateTime) - 116444736000000000LL; }
    t->tv_sec = (time_t)(v / 10000000); t->tv_nsec = (long)(v % 10000000) * 100; return 0;
}
int nanosleep(const struct timespec *t, struct timespec *left) { Sleep((DWORD)(t->tv_sec * 1000 + t->tv_nsec / 1000000)); return 0; }
int usleep(unsigned us) { Sleep((us + 999) / 1000); return 0; }
size_t strnlen(const char *s, size_t n) { size_t i = 0; while (i < n && s[i]) i++; return i; }
char *mkdtemp(char *name)
{
    size_t n = strlen(name); int i;
    for (i = 0; i < 1000; i++) { char d[7]; sprintf(d, "%06x", (unsigned)(GetCurrentProcessId() * 1009 + GetTickCount() + i) & 0xffffff); memcpy(name + n - 6, d, 6); if (!_mkdir(name)) return name; }
    return NULL;
}
int pixp_putenv_s(const char *n, const char *v) { char *s = malloc(strlen(n) + strlen(v) + 2); sprintf(s, "%s=%s", n, v); return _putenv(s); }
