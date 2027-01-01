/* cputest.com: a DOS program that hashes what the processor makes of many operations, a line for each group.
   The lines must be the same with core=normal and core=dynamic, and on another PC emulator.
   cputest        the groups, then how many 18.2 Hz ticks a fixed piece of work took (the line "ticks")
   cputest g      mode 13h: a picture with a palette, until a key is pressed
   cputest s      a tone of about 440 Hz from the AdLib for 3 seconds
   Built by build.sh (gcc -m16, a flat .com). */
typedef unsigned char u8; typedef unsigned short u16; typedef unsigned int u32;
#define CFLAG 0x001
#define ARITH 0x8d5          /* CF PF AF ZF SF OF */
#define LOGIC 0x8c5          /* without AF, undefined */
#define SHIFT1 0x8c5
#define SHIFTN 0x0c5         /* OF is defined for a count of 1 alone */
static void dosputc(char c) { __asm__ volatile("int $0x21" : : "a"(0x0200), "d"(c) : "cc"); }
static void puts_(const char *s) { while (*s) dosputc(*s++); }
static void hex(u32 v) { int i; for (i = 28; i >= 0; i -= 4) dosputc("0123456789abcdef"[(v >> i) & 15]); }
static u32 h, seed;
static void mix(u32 v) { h ^= v; h = (h << 5) | (h >> 27); h = h * 0x9E3779B1u + 0x7F4A7C15u; }
static u32 rnd(void) { seed = seed * 1664525u + 1013904223u; return seed ^ (seed >> 15); }
static const u32 edge[] = { 0, 1, 2, 0x7f, 0x80, 0xff, 0x7fff, 0x8000, 0xffff, 0x7fffffff, 0x80000000u, 0xffffffffu };
static u32 val(void) { u32 r = rnd(); return (r & 3) ? rnd() : edge[(r >> 8) % 12]; }
static void begin(u32 s) { h = 0; seed = s; }
static void end(const char *n) { puts_(n); dosputc(' '); hex(h); puts_("\r\n"); }

#define BIN(op, sfx, T, con, mask) { T a = (T)val(), b = (T)val(); u32 f; \
    __asm__ volatile("pushfl; popl %1; andl $~1,%1; orl %4,%1; pushl %1; popfl; " op sfx " %3,%0; pushfl; popl %1" \
        : con(a), "=&r"(f) : "0"(a), con2(b), "r"(rnd() & 1) : "cc"); mix(a); mix(f & (mask)); }
#define con2(x) "q"(x)
#define ALU(op, mask) BIN(op, "b", u8, "=q", mask) BIN(op, "w", u16, "=q", mask) BIN(op, "l", u32, "=q", mask)
#define SH(op, sfx, T, n, mask) { T a = (T)val(); u32 f; u8 c = (u8)(n); \
    __asm__ volatile("pushfl; popl %1; andl $~0x8d5,%1; pushl %1; popfl; " op sfx " %%cl,%0; pushfl; popl %1" \
        : "=q"(a), "=&r"(f) : "0"(a), "c"(c) : "cc"); mix(a); mix(f & (mask)); }
#define SHIFTS(op, m1, mn) SH(op, "b", u8, 1, m1) SH(op, "w", u16, 1, m1) SH(op, "l", u32, 1, m1) \
    SH(op, "b", u8, 1 + rnd() % 7, mn) SH(op, "w", u16, 1 + rnd() % 15, mn) SH(op, "l", u32, 1 + rnd() % 31, mn)

static u8 buf[1024], buf2[1024];

static void alu(void) { int i; begin(1); for (i = 0; i < 3000; i++) { ALU("add", ARITH) ALU("adc", ARITH) ALU("sub", ARITH) ALU("sbb", ARITH) ALU("cmp", ARITH) } end("arith"); }
static void logic(void) { int i; begin(2); for (i = 0; i < 3000; i++) { ALU("and", LOGIC) ALU("or", LOGIC) ALU("xor", LOGIC) ALU("test", LOGIC) } end("logic"); }
static void unary(void) { int i; begin(3); for (i = 0; i < 3000; i++) {
#define UN(op, T, m) { T a = (T)val(); u32 f; __asm__ volatile(op " %0; pushfl; popl %1" : "=q"(a), "=r"(f) : "0"(a) : "cc"); mix(a); mix(f & (m)); }
    UN("incb", u8, ARITH & ~1) UN("incw", u16, ARITH & ~1) UN("incl", u32, ARITH & ~1) UN("decb", u8, ARITH & ~1) UN("decw", u16, ARITH & ~1) UN("decl", u32, ARITH & ~1)
    UN("negb", u8, ARITH) UN("negw", u16, ARITH) UN("negl", u32, ARITH) UN("notb", u8, 0) UN("notw", u16, 0) UN("notl", u32, 0) } end("unary"); }
static void shifts(void) { int i; begin(4); for (i = 0; i < 2000; i++) { SHIFTS("shl", SHIFT1, SHIFTN) SHIFTS("shr", SHIFT1, SHIFTN) SHIFTS("sar", SHIFT1, SHIFTN) } end("shift"); }
static void rotates(void) { int i; begin(5); for (i = 0; i < 2000; i++) { SHIFTS("rol", 0x801, 1) SHIFTS("ror", 0x801, 1) SHIFTS("rcl", 0x801, 1) SHIFTS("rcr", 0x801, 1) } end("rotate"); }
static void dshift(void) { int i; begin(6); for (i = 0; i < 3000; i++) { u32 a = val(), b = val(), f; u8 c = 1 + rnd() % 31;
    __asm__ volatile("shldl %%cl,%3,%0; pushfl; popl %1" : "=r"(a), "=r"(f) : "0"(a), "r"(b), "c"(c) : "cc"); mix(a); mix(f & SHIFTN);
    __asm__ volatile("shrdl %%cl,%3,%0; pushfl; popl %1" : "=r"(a), "=r"(f) : "0"(a), "r"(b), "c"(c) : "cc"); mix(a); mix(f & SHIFTN);
    { u16 x = (u16)a, y = (u16)b; c = 1 + (c & 14); __asm__ volatile("shldw %%cl,%2,%0" : "=r"(x) : "0"(x), "r"(y), "c"(c) : "cc"); mix(x);
      __asm__ volatile("shrdw %%cl,%2,%0" : "=r"(x) : "0"(x), "r"(y), "c"(c) : "cc"); mix(x); } } end("dshift"); }
static void muldiv(void) { int i; begin(7); for (i = 0; i < 4000; i++) { u32 a = val(), b = val() | 1, lo, hi, f; 
    __asm__ volatile("mull %4; pushfl; popl %2" : "=a"(lo), "=d"(hi), "=r"(f) : "0"(a), "r"(b) : "cc"); mix(lo); mix(hi); mix(f & 0x801);
    __asm__ volatile("imull %4; pushfl; popl %2" : "=a"(lo), "=d"(hi), "=r"(f) : "0"(a), "r"(b) : "cc"); mix(lo); mix(hi); mix(f & 0x801);
    __asm__ volatile("imull %2,%0" : "=r"(lo) : "0"(a), "r"(b) : "cc"); mix(lo);
    hi = val() % b; __asm__ volatile("divl %4" : "=a"(lo), "=d"(hi) : "0"(a), "1"(hi), "r"(b) : "cc"); mix(lo); mix(hi);
    { int q, r; int d = (int)(b & 0x7fffffff); __asm__ volatile("cltd; idivl %3" : "=a"(q), "=&d"(r) : "0"(a), "r"(d) : "cc"); mix(q); mix(r); }
    { u16 q = (u16)a, r, d = (u16)b; __asm__ volatile("xorw %%dx,%%dx; divw %3" : "=a"(q), "=&d"(r) : "0"(q), "r"(d) : "cc"); mix(q); mix(r);
      __asm__ volatile("mulw %3" : "=a"(q), "=d"(r) : "0"(q), "r"(d) : "cc"); mix(q); mix(r); }
    { u16 x = a & 0xff; u8 d = (u8)b; __asm__ volatile("divb %2" : "=a"(x) : "0"(x), "q"(d) : "cc"); mix(x); __asm__ volatile("imulb %2" : "=a"(x) : "0"(x), "q"(d) : "cc"); mix(x); } } end("muldiv"); }
static void misc(void) { int i; begin(8); for (i = 0; i < 4000; i++) { u32 a = val(), b = val(), f, t; u8 c;
    __asm__ volatile("bswapl %0" : "=r"(a) : "0"(a)); mix(a);
    __asm__ volatile("movsbl %b1,%0" : "=r"(t) : "q"(a)); mix(t); __asm__ volatile("movzwl %w1,%0" : "=r"(t) : "r"(a)); mix(t); __asm__ volatile("movswl %w1,%0" : "=r"(t) : "r"(a)); mix(t);
    t = 0; __asm__ volatile("bsfl %1,%0" : "=r"(t) : "r"(b | 0x10000)); mix(t); __asm__ volatile("bsrl %1,%0" : "=r"(t) : "r"(b | 1)); mix(t);
    __asm__ volatile("btcl %2,%0; pushfl; popl %1" : "=r"(a), "=r"(f) : "r"(b), "0"(a) : "cc"); mix(a); mix(f & 1);
    __asm__ volatile("cmpl %2,%1; setl %0" : "=q"(c) : "r"(a), "r"(b) : "cc"); mix(c); __asm__ volatile("cmpl %2,%1; seta %0" : "=q"(c) : "r"(a), "r"(b) : "cc"); mix(c);
    __asm__ volatile("cmpb %b2,%b1; setg %0" : "=q"(c) : "q"(a), "q"(b) : "cc"); mix(c); __asm__ volatile("cmpw %w2,%w1; setbe %0" : "=q"(c) : "r"(a), "r"(b) : "cc"); mix(c);
    __asm__ volatile("testb %b1,%b1; setp %0" : "=q"(c) : "q"(a) : "cc"); mix(c);
    { u16 x = (u16)a; __asm__ volatile("aam" : "=a"(x) : "0"(x) : "cc"); mix(x); __asm__ volatile("aad" : "=a"(x) : "0"(x) : "cc"); mix(x);
      x = ((b % 10) << 4 | (a % 10)) + ((a & 7) << 4 | (b & 7)); x &= 0x99; __asm__ volatile("clc; addb $0x15,%%al; daa" : "=a"(x) : "0"(x) : "cc"); mix(x & 0xff); } } end("misc"); }
static void strings(void) { int i, j; begin(9); for (i = 0; i < 1024; i++) buf[i] = (u8)rnd();
    for (i = 0; i < 300; i++) { void *s = buf + rnd() % 400, *d = buf2 + rnd() % 400; u32 n = rnd() % 100, f;
    __asm__ volatile("cld; rep movsb" : "+S"(s), "+D"(d), "+c"(n) : : "memory"); mix((u8 *)s - buf); mix((u8 *)d - buf2); n = rnd() % 60;
    __asm__ volatile("rep movsw" : "+S"(s), "+D"(d), "+c"(n) : : "memory"); n = rnd() % 30; __asm__ volatile("rep movsl" : "+S"(s), "+D"(d), "+c"(n) : : "memory");
    d = buf2 + rnd() % 500; n = rnd() % 40; __asm__ volatile("rep stosl" : "+D"(d), "+c"(n) : "a"(rnd()) : "memory");
    s = buf + 500; d = buf2 + rnd() % 400; n = 1 + rnd() % 50; __asm__ volatile("repe cmpsb; pushfl; popl %3" : "+S"(s), "+D"(d), "+c"(n), "=r"(f) : : "memory", "cc"); mix(n); mix(f & ARITH);
    d = buf; n = 1000; __asm__ volatile("repne scasb" : "+D"(d), "+c"(n) : "a"(rnd()) : "cc"); mix(n);
    s = buf + 900; d = buf2 + 900; n = 20; __asm__ volatile("std; rep movsw; cld" : "+S"(s), "+D"(d), "+c"(n) : : "memory"); mix((u8 *)s - buf); }
    for (j = 0; j < 1024; j += 4) mix(*(u32 *)(buf2 + j)); end("string"); }
/* unaligned and across a 4 KB page (a .com has 64 KB) */
static void memory(void) { int i; u8 *p = (u8 *)0xA000; begin(10); for (i = 0; i < 0x2000; i++) p[i] = (u8)rnd();
    for (i = 0; i < 8000; i++) { u32 o = rnd() % 0x1ff0; u32 *q = (u32 *)(p + o); *q += rnd(); mix(*q); *(u16 *)(p + 0xffe + (i & 3)) ^= (u16)i; mix(*(u32 *)(p + 0xffd)); } end("memory"); }
/* code written over while it runs: the immediate of an instruction just ahead, then of one in a routine called */
static u8 rout[16];
static void smc(void) { int i; begin(11); rout[0] = 0x66; rout[1] = 0xb8; rout[6] = 0x66; rout[7] = 0xc3; /* mov eax,imm32; retl */
    for (i = 0; i < 3000; i++) { u32 r; *(u32 *)(rout + 2) = rnd(); __asm__ volatile("calll *%1" : "=a"(r) : "r"(rout) : "memory"); mix(r);
    __asm__ volatile("movb %b1,1f+1; jmp 1f; 1: .byte 0xb0,0; movzbl %%al,%%eax" : "=a"(r) : "q"(rnd()) : "memory"); mix(r); } end("selfmod"); }
static void fpu(void) { int i; begin(12); __asm__ volatile("fninit"); for (i = 0; i < 2000; i++) { double a = (int)rnd(), b = (int)(rnd() | 1), r; float g; int n; u16 sw; u32 *w = (u32 *)&r;
    __asm__ volatile("faddp" : "=t"(r) : "0"(a), "u"(b) : "st(1)"); mix(w[0]); mix(w[1]); __asm__ volatile("fdivrp" : "=t"(r) : "0"(b), "u"(a) : "st(1)"); mix(w[0]); mix(w[1]);
    __asm__ volatile("fmulp" : "=t"(r) : "0"(a), "u"(b) : "st(1)"); mix(w[0] & ~0xfff); mix(w[1]); __asm__ volatile("fabs; fsqrt" : "=t"(r) : "0"(a)); g = (float)r; mix(*(u32 *)&g);
    __asm__ volatile("fistpl %0" : "=m"(n) : "t"(a / 3.0) : "st"); mix(n); __asm__ volatile("fcompp; fnstsw %0" : "=a"(sw) : "t"(a), "u"(b) : "st", "st(1)"); mix(sw & 0x4500);
    __asm__ volatile("fsin" : "=t"(r) : "0"(a / 1e9)); n = (int)(r * 1e6); mix(n); } end("fpu"); }
/* real-mode segments: stores through es to the text screen's spare page and back */
static void segs(void) { int i; begin(13); for (i = 0; i < 4000; i++) { u16 v = (u16)rnd(), r, o = (rnd() % 0x1f00) + 0x4000; 
    __asm__ volatile("pushw %%es; movw $0xb800,%%ax; movw %%ax,%%es; movw %2,%%es:(%1); movw %%es:(%1),%0; popw %%es" : "=&r"(r) : "b"((u32)o), "r"(v) : "ax", "memory"); mix(r); } end("segment"); }
/* 32-bit protected mode, paging on (start.S): what extended DOS games run in */
extern u32 pmode(u32 *work, u32 rounds);
static void prot(void) { int i; begin(15); for (i = 0; i < 256; i++) ((u32 *)buf)[i] = rnd(); mix(pmode((u32 *)buf, 60000)); for (i = 0; i < 256; i++) mix(((u32 *)buf)[i]); end("pmode"); }
static u32 ticks(void) { u32 t; __asm__ volatile("pushw %%es; xorw %%ax,%%ax; movw %%ax,%%es; movl %%es:0x46c,%0; popw %%es" : "=r"(t) : : "eax"); return t; }
static void speed(void) { u32 i, t, a = 1; begin(14); t = ticks(); while (ticks() == t) ; t = ticks();
    for (i = 0; i < 3000000u; i++) { a = a * 69069 + i; buf[a >> 22] += (u8)a; } mix(a); end("work"); t = ticks() - t; puts_("ticks "); hex(t); puts_("\r\n"); }
static void outb(u16 p, u8 v) { __asm__ volatile("outb %0,%1" : : "a"(v), "d"(p)); }
static u8 inb(u16 p) { u8 v; __asm__ volatile("inb %1,%0" : "=a"(v) : "d"(p)); return v; }
static void opl(u8 r, u8 v) { int i; outb(0x388, r); for (i = 0; i < 6; i++) inb(0x388); outb(0x389, v); for (i = 0; i < 35; i++) inb(0x388); }
/* the timer of the AdLib, as games look for the card, and the reset of the Sound Blaster's DSP */
static void sound(void) { u8 a, b; int i; opl(4, 0x60); opl(4, 0x80); a = inb(0x388); opl(2, 0xff); opl(4, 0x21); for (i = 0; i < 400; i++) inb(0x388); b = inb(0x388); opl(4, 0x60); opl(4, 0x80);
    puts_((a & 0xe0) == 0 && (b & 0xe0) == 0xc0 ? "adlib found\r\n" : "adlib MISSING\r\n");
    outb(0x226, 1); for (i = 0; i < 200; i++) inb(0x388); outb(0x226, 0); for (i = 0; i < 20000 && !(inb(0x22e) & 0x80); i++) ; puts_(inb(0x22a) == 0xaa ? "sb found\r\n" : "sb MISSING\r\n"); }
static void picture(void) { int x, y, i; __asm__ volatile("int $0x10" : : "a"(0x13)); outb(0x3c8, 0);
    for (i = 0; i < 256; i++) { outb(0x3c9, i >> 2); outb(0x3c9, (i * 2 & 255) >> 2); outb(0x3c9, 63 - (i >> 2)); }
    for (y = 0; y < 200; y++) for (x = 0; x < 320; x++) { u8 c = (u8)((x - 160) * (x - 160) / 64 + (y - 100) * (y - 100) / 32 + (x ^ y) / 8);
        __asm__ volatile("pushw %%es; movw $0xa000,%%ax; movw %%ax,%%es; movb %1,%%es:(%0); popw %%es" : : "b"((u32)(y * 320 + x)), "q"(c) : "ax", "memory"); }
    __asm__ volatile("int $0x16" : : "a"(0) : "cc"); __asm__ volatile("int $0x10" : : "a"(3)); }
static void tone(void) { static const u8 r[][2] = { {0x20,1},{0x40,0x10},{0x60,0xf0},{0x80,0x77},{0x23,1},{0x43,0},{0x63,0xf0},{0x83,0x77},{0xa0,0x44},{0xb0,0x32} }; u32 i, t;
    for (i = 0; i < sizeof(r) / 2; i++) opl(r[i][0], r[i][1]); t = ticks(); while (ticks() - t < 55) ; opl(0xb0, 0x12); puts_("tone played\r\n"); }
void main_(void) { const u8 *c = (const u8 *)0x81; int n = *(const u8 *)0x80; while (n-- > 0) { if (*c == 'g') { picture(); return; } if (*c == 's') { tone(); return; } c++; }
    alu(); logic(); unary(); shifts(); rotates(); dshift(); muldiv(); misc(); strings(); memory(); smc(); fpu(); segs(); prot(); sound(); speed(); puts_("done\r\n"); }
