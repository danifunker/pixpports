/* armrt.c: what the compilers for 32-bit ARM Windows call to turn 64-bit integers into floating point and back. The
   C run-time of a later Windows has them; XP's has not. None may be written with such a conversion itself. */
typedef unsigned int u32;
typedef unsigned long long u64;
typedef long long s64;
#define TWO32 4294967296.0

double __u64tod(u64 v) { return (double)(u32)(v >> 32) * TWO32 + (double)(u32)v; }
double __i64tod(s64 v) { return (double)(int)(v >> 32) * TWO32 + (double)(u32)v; }
/* (to single by way of double: the bits double has no room for are kept as one, so that it rounds once) */
static u64 sticky(u64 v) { return v >> 53 ? (v | ((v & 0x7ff) + 0x7ff)) & ~0x7ffULL : v; }
float __u64tos(u64 v) { return (float)__u64tod(sticky(v)); }
float __i64tos(s64 v) { return v < 0 ? -(float)__u64tod(sticky(0 - (u64)v)) : (float)__u64tod(sticky((u64)v)); }
u64 __dtou64(double d)
{
    u32 h, l;
    if (!(d > 0)) return 0;
    if (d >= 18446744073709551616.0) return ~0ULL;
    h = (u32)(d / TWO32); l = (u32)(d - (double)h * TWO32);
    return (u64)h << 32 | l;
}
s64 __dtoi64(double d)
{
    if (d != d) return 0;
    if (d >= 9223372036854775808.0) return 0x7fffffffffffffffLL;
    if (d <= -9223372036854775808.0) return (s64)0x8000000000000000ULL;
    return d < 0 ? (s64)(0 - __dtou64(-d)) : (s64)__dtou64(d);
}
u64 __stou64(float f) { return __dtou64(f); }
s64 __stoi64(float f) { return __dtoi64(f); }
