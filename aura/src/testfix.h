/* testfix.h: what the host tool and the tests ask of a C library, beyond xpfix.h (testlib.c) */
#define _putenv_s pixp_putenv_s
int pixp_putenv_s(const char *n, const char *v);
#include "testposix.h"
#define CLOCK_REALTIME 0
#define CLOCK_MONOTONIC 1
#define CLOCK_PROCESS_CPUTIME_ID 2
int clock_gettime(int which, struct timespec *t);
int nanosleep(const struct timespec *t, struct timespec *left);
int usleep(unsigned us);
char *mkdtemp(char *name);
size_t strnlen(const char *s, size_t n);
