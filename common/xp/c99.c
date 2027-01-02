/* c99.c: functions of C99's math.h that msvcrt.dll has not */
#include <math.h>
#undef exp2f
#undef hypotf
#undef signbit
#undef copysign
double copysign(double x, double y);
float exp2f(float x) { return (float)pow(2.0, x); }
float hypotf(float x, float y) { return (float)sqrt((double)x * x + (double)y * y); }
int signbit(double x) { union { double d; long long i; } u; u.d = x; return u.i < 0; }
#undef exp2
double exp2(double x) { return pow(2.0, x); }
#undef truncf
/* (by way of fabs: the 32-bit port's floor and ceil can give a zero of the wrong sign) */
float truncf(float x) { return (float)copysign(floor(fabs(x)), x); }
#undef rint
double rint(double x)   /* (the nearest whole number, the even one of two) */
{
    volatile double t;
    if (!(fabs(x) < 4503599627370496.0)) return x;
    t = (x < 0 ? -x : x) + 4503599627370496.0; t -= 4503599627370496.0;
    return x < 0 || signbit(x) ? -t : t;
}
#undef round
#undef roundf
#undef trunc
#undef log2
#undef fmin
#undef fmax
#undef fminf
#undef fmaxf
#undef copysign
#undef copysignf
#undef scalbn
#undef hypot
double trunc(double x) { return copysign(floor(fabs(x)), x); }
double round(double x) { double t; if (!(fabs(x) < 4503599627370496.0)) return x; t = floor(fabs(x)); if (fabs(x) - t >= 0.5) t += 1; return copysign(t, x); }
float roundf(float x) { return (float)round(x); }
double log2(double x)
{
    int e; double m = frexp(x, &e);
    if (!(x > 0) || x - x != 0) return log(x);
    return m == 0.5 ? e - 1 : log(m) * 1.4426950408889634074 + e;       /* (the powers of two exactly) */
}
double fmin(double x, double y) { return x != x ? y : y != y ? x : x < y ? x : y; }
double fmax(double x, double y) { return x != x ? y : y != y ? x : x > y ? x : y; }
float fminf(float x, float y) { return x != x ? y : y != y ? x : x < y ? x : y; }
float fmaxf(float x, float y) { return x != x ? y : y != y ? x : x > y ? x : y; }
double copysign(double x, double y) { return signbit(x) == signbit(y) ? x : -x; }
float copysignf(float x, float y) { return (float)copysign(x, y); }
double scalbn(double x, int n) { return ldexp(x, n); }
double hypot(double x, double y)
{
    double a = fabs(x), b = fabs(y), t;
    if (a < b) { t = a; a = b; b = t; }
    if (a == 0 || a - a != 0) return a + b;
    b /= a; return a * sqrt(1 + b * b);
}
float asinhf(float x) { double a = fabs(x), r = log(a + sqrt(a * a + 1)); return (float)(x < 0 ? -r : r); }
float erff(float f)     /* (its series below 3, the continued fraction above) */
{
    double x = fabs(f), r, t; int n;
    if (f != f) return f;
    if (x < 3) for (r = t = x, n = 1; n < 60; n++) { t *= -x * x / n; r += t / (2 * n + 1); }
    else if (x < 6) { for (t = 0, n = 40; n > 0; n--) t = n / 2.0 / (x + t); r = 0.88622692545275801365 - exp(-x * x) / (x + t) / 2; }
    else return f < 0 ? -1.f : 1.f;
    r *= 1.1283791670955125739;
    return (float)(f < 0 ? -r : r);
}
#undef rintf
float rintf(float x) { return (float)rint(x); }
