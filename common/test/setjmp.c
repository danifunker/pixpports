/* setjmp.c: jumps back over 1 to 40 frames, 2000 times; prints PASS. Built by setjmp.sh */
#include <setjmp.h>
#include <stdio.h>
static jmp_buf j; static jmp_buf *volatile h;
__declspec(noinline) void deep(int n) { volatile char b[200]; b[0] = n; if (n) deep(n - 1); else longjmp(*h, 1); b[1] = 1; }
int main(void)
{
    int i, bad = 0;
    for (i = 0; i < 2000; i++) { jmp_buf l; int e; h = &l; e = setjmp(l); if (e == 0) { deep(i % 40); bad++; } else if (e != 1) bad++; }
    puts(bad ? "FAIL" : "PASS"); return 0;
}
