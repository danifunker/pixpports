/* c99more.c: the functions of C99 that quickjs and Aura use and ../../common/xp/c99.c has not; the seven long ones are
   those of the win32 port of Aura (src/platform/win32/nt_crt/nt_math.c, MIT licence, see COPYING.txt) */
#include <stdlib.h>
long lrint(double x) { return (long)rint(x); }
float cbrtf(float x) { return (float)cbrt(x); }
float strtof(const char *s, char **end) { return (float)strtod(s, end); }

/* Kahan's forms: the error of the rounded 1 + x (or exp(x)) cancels. */
double log1p(double x) {
    double u = 1 + x;
    if (u == 1) {
        return x;
    }
    if (u - u != 0) {
        return u != u || x < 0 ? (double)NAN : x;
    }
    if (u < 0) {
        return (double)NAN;
    }
    return u == 0 ? -HUGE_VAL : log(u) * (x / (u - 1));
}

double expm1(double x) {
    if (x != x || x > 709.8) {
        return x != x ? x : HUGE_VAL;
    }
    if (x < -40) {
        return -1;
    }
    double u = exp(x);
    if (u == 1) {
        return x;
    }
    double um1 = u - 1;
    return um1 == -1 ? -1 : fabs(x) > 1 ? um1 : um1 * (x / log(u));
}

double cbrt(double x) {
    if (x == 0 || x - x != 0) {
        return x;
    }
    double a = fabs(x), r = pow(a, 1.0 / 3);
    r -= (r - a / (r * r)) / 3; /* one step of Newton's method */
    return copysign(r, x);
}

double asinh(double x) {
    double a = fabs(x);
    if (a == 0 || a - a != 0) {
        return x;
    }
    double r = a > 1e8 ? log(a) + M_LN2 : log1p(a + a * a / (1 + sqrt(a * a + 1)));
    return copysign(r, x);
}

double acosh(double x) {
    if (!(x >= 1)) {
        return (double)NAN;
    }
    double t = x - 1;
    return x > 1e8 ? log(x) + M_LN2 : log1p(t + sqrt(2 * t + t * t));
}

double atanh(double x) {
    double a = fabs(x);
    if (!(a <= 1)) {
        return (double)NAN;
    }
    if (a == 1) {
        return copysign(HUGE_VAL, x);
    }
    return a == 0 ? x : copysign(0.5 * log1p(2 * a / (1 - a)), x);
}
