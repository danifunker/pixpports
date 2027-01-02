/* pthread.h: what Aura's tests use of it (a thread with a big stack, to wait for) */
#pragma once
#include <windows.h>
#include <process.h>
#include <stdlib.h>
typedef struct { HANDLE h; void *(*f)(void *); void *a, *r; } *pthread_t;
static __declspec(thread) pthread_t pixp_self;      /* (NULL in the first thread) */
#define pthread_self() pixp_self
#define pthread_equal(a, b) ((a) == (b))
typedef struct { size_t stack; } pthread_attr_t;
#define pthread_attr_init(a) ((a)->stack = 0, 0)
#define pthread_attr_setstacksize(a, n) ((a)->stack = (n), 0)
#define pthread_attr_destroy(a) 0
static unsigned __stdcall pixp_thread(void *p) { pthread_t t = p; pixp_self = t; t->r = t->f(t->a); return 0; }
static __inline int pthread_create(pthread_t *t, const pthread_attr_t *a, void *(*f)(void *), void *arg)
{
    *t = calloc(1, sizeof **t); (*t)->f = f; (*t)->a = arg;
    (*t)->h = (HANDLE)_beginthreadex(NULL, a ? (unsigned)a->stack : 0, pixp_thread, *t, 0x10000 /* STACK_SIZE_PARAM_IS_A_RESERVATION */, NULL);
    return (*t)->h ? 0 : 11;
}
static __inline int pthread_join(pthread_t t, void **r) { WaitForSingleObject(t->h, INFINITE); CloseHandle(t->h); if (r) *r = t->r; free(t); return 0; }
