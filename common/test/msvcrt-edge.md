# PiXPSP1 bug report: wrong results from msvcrt.dll's maths

Found while porting Python 3.9. Measured on 2027-01-02 by calling `msvcrt.dll` directly, bit for bit, in QEMU:
**54 of 208 cases wrong on 32-bit ARM, 47 on ARM64.** The processor itself is right: flush-to-zero is off, and `DBL_MIN / 2` is correct.

The code is the portable C of `base\crts\fpw32\tran`. x86 Windows XP uses x87 code for most of these functions, so x86 programs never met it
(that is from reading the source; x86 XP was not run for comparison).

## 1. `floor` and `ceil` give a zero of the wrong sign (32-bit ARM only)

| Call | Got | Right |
|---|---|---|
| `floor(0.5)`, and any x from 0 to 1 | `-0.0` | `0.0` |
| `ceil(-5e-324)` | `0.0` | `-0.0` |

**Cause:** `tran\arm\frnd.asm` adds and subtracts 2^52. With rounding set to down, x - x is -0; with up, +0.
**Fix:** give the result the sign of the argument. ARM64 uses `frinti` and is right.

## 2. `sin`, `cos` and `tan` give NaN for large numbers (both ports)

| Call | Got | Right |
|---|---|---|
| `sin(1e15)` | NaN | 0.858272793170236 |
| `cos(1e22)` | NaN | 0.523214785395139 |

**Cause:** `sincos.c` returns an error from `YMAX` = 2.2e8 on, `tan.c` from 2.98e8 on.
**Fix:** reduce large arguments properly (Payne-Hanek, as fdlibm's `__ieee754_rem_pio2` does) in place of the error.

## 3. `atan2` with zeros (both ports)

| Call | Got | Right |
|---|---|---|
| `atan2(0, 0)` | NaN | 0 (Microsoft's documentation says 0 too) |
| `atan2(0, -0.0)` | NaN | pi |
| `atan2(-0.0, 1)` | `0.0` | `-0.0` |
| `atan2(-0.0, -1)` | pi | -pi |

**Cause:** `atan.c` treats two zeros as a domain error, and tests the sign with `v < 0`, which is false for -0.0.
**Fix:** for v == 0 return v when u is positive or +0, else pi with the sign of v. Take the sign from the sign bit.

## 4. `ldexp` with a huge exponent (both ports)

`ldexp(1, 2147483647)` gives 0; right is infinity. Exponents up to 100000 are fine.

**Cause:** in `ldexp.c`, `if (ABS(exp) > INT_MAX)` is never true, so `oldexp + exp` overflows.
**Fix:** limit `exp` to about +-5000 before the addition.

## 5. Denormal arguments (both ports)

| Call | Got | Right |
|---|---|---|
| `acos(5e-324)` | about 1.1e-308 | pi/2 |
| `asin`, `sin`, `tan`, `sinh`, `tanh` of 1e-310 | about 1.12e-308 | 1e-310 |

**Cause:** these paths call `_add_exp(x, IEEE_ADJUST)`, which sets the exponent without normalising a denormal: a leading 1 appears that was not there.
In `asincos.c` the same path also ignores that `acos` was asked for.
**Fix:** return x itself for a denormal argument, and pi/2 for `acos`. `tanh.c`, `tan.c` and `sincosh.c` need the same.

## 6. Results below 2.2e-308 become 0 (both ports, least important)

`exp(-710)` gives 0, right is 4.48e-309; `pow(2, -1050)` gives 0, right is 8.29e-317.

**Cause:** in `exp.c` the limit `UFLX` is ln of the smallest *normal* number, although its comment describes the lower, scaled one. `pow` shows the same; its source was not read.

## Not a bug

`cos` and `tan` close to odd multiples of pi/2 differ in the last digits (`tan(pi/2)` is 1.633178e16 here, 1.633124e16 from glibc).
The code reduces with a pi of 66 bits on purpose, as the x87 does. A fix for item 2 would improve it as well.

## Test

`common/test/msvcrt-edge.sh` builds `edge-arm32.exe` and `edge-arm64.exe`. They print `BAD` for each wrong case and return 1 if there is any.
Only the cases under "Not a bug" should remain. The right values are glibc's.
