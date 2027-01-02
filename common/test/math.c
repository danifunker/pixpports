/* math.c: prints common/xp/c99.c's functions over many values; to compare PiXP's output with Linux's (math.sh) */
#include <stdio.h>
#include <math.h>
#ifdef _WIN32
#include "../xp/math99.h"
#endif
static unsigned long long r = 88172645463325252ull;
static double rnd(double m) { r ^= r << 13; r ^= r >> 7; r ^= r << 17; return ((double)(r >> 11) / 9007199254740992.0 * 2 - 1) * m; }
static void p(const char *n, double x, double y) { union { double d; unsigned u[2]; } v; v.d = y; printf("%s %.17g %08x%08x %.17g\n", n, x, v.u[1], v.u[0], y); }
int main(void)
{
    static const double s[] = { 0, 0.5, -0.5, 1.5, -1.5, 2.5, 1, -1, 2, 8, 0.25, 4503599627370497.0, 0.49999999999999994, 1e300, -3 };
    int i;
    for (i = 0; i < 400; i++) {
        double x = i < 15 ? s[i] : rnd(i & 1 ? 8 : 1000), y = rnd(50); float f = (float)x;
        p("rint", x, rint(x)); p("round", x, round(x)); p("trunc", x, trunc(x)); p("roundf", f, roundf(f)); p("rintf", f, rintf(f)); p("truncf", f, truncf(f));
        p("~exp2", y, exp2(y)); p("~exp2f", f / 10, exp2f(f / 10)); if (x > 0) p("~log2", x, log2(x)); p("~erff", f, erff(f)); p("~asinhf", f, asinhf(f));
        p("fmin", x, fmin(x, y)); p("fmax", x, fmax(x, y)); p("copysign", x, copysign(x, y)); p("scalbn", x, scalbn(x, 5)); if (i < 12 || i > 14) p("~hypot", x, hypot(x, y));
    }
    return 0;
}
