/* msvcrt-edge.c: results of msvcrt.dll at the edges of double, bit for bit, against the right ones (C99 annex F; glibc) */
#include <windows.h>
#include <stdio.h>
typedef double (__cdecl *F1)(double); typedef double (__cdecl *F2)(double,double); typedef double (__cdecl *FI)(double,int);
typedef union { double d; unsigned __int64 u; } B;
static HMODULE m; static int bad, n;
static double D(unsigned __int64 u) { B b; b.u = u; return b.d; }
static void out(const char *f, const char *args, double r, unsigned __int64 want, int ulps) {
    B b; __int64 d; b.d = r; d = (__int64)(b.u - want); if (d < 0) d = -d; n++;
    { int ok = b.u == want || ((b.u ^ want) >> 63 == 0 && d <= ulps); if (!ok) bad++;
    printf("%-4s %-6s %-36s got %08x%08x want %08x%08x\n", ok ? "ok" : "BAD", f, args, (unsigned)(b.u >> 32), (unsigned)b.u, (unsigned)(want >> 32), (unsigned)want); }
}
static unsigned fpc(void) {
#if defined(__aarch64__)
    unsigned __int64 v; __asm__ volatile("mrs %0, fpcr" : "=r"(v)); return (unsigned)v;
#else
    unsigned v; __asm__ volatile("vmrs %0, fpscr" : "=r"(v)); return v;
#endif
}
int main(void) {
#include "msvcrt-edge.h"
    int i; char a[80]; unsigned (__cdecl *cf)(unsigned, unsigned);
    volatile double tiny; B b; m = GetModuleHandleA("msvcrt.dll"); if (!m) m = LoadLibraryA("msvcrt.dll");
    cf = (void *)GetProcAddress(m, "_controlfp");
    printf("FP control register %08x (bit 24 = flush to zero), _controlfp %08x\n", fpc(), cf ? cf(0, 0) : 0);
    tiny = D(0x0010000000000000ull); tiny = tiny / 2; b.d = tiny; printf("the processor: DBL_MIN / 2 = %08x%08x (want 0008000000000000)\n", (unsigned)(b.u >> 32), (unsigned)b.u);
    for (i = 0; i < (int)(sizeof c / sizeof *c); i++) {
        void *p = (void *)GetProcAddress(m, c[i].f); double x = D(c[i].x), y = D(c[i].y), r;
        if (!p) { printf("no %s\n", c[i].f); continue; }
        r = c[i].k == 1 ? ((F1)p)(x) : c[i].k == 2 ? ((F2)p)(x, y) : ((FI)p)(x, c[i].n);
        out(c[i].f, c[i].a, r, c[i].w, c[i].ulps);
    }
    printf("%d of %d wrong\n", bad, n); return bad != 0;
}
