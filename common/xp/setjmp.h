/* setjmp.h: Windows XP's, and for ARM64 a setjmp that gives no frame. With one (what the compiler passes), longjmp
   unwinds the stack to it, which on PiXPSP1 ends the program when it is more than two frames away (common/test/
   setjmp.c); without, it restores the registers, all that C needs. */
#include_next <setjmp.h>
#if defined(_M_ARM64) && !defined(PIXP_SETJMP)
#define PIXP_SETJMP
int __cdecl pixp_setjmp(jmp_buf b, void *frame) __asm__("_setjmpex") __attribute__((returns_twice));
#undef setjmp
#define setjmp(b) pixp_setjmp(b, 0)
#endif
