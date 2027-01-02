/* emmintrin.h: the few SSE instructions Process Hacker names, in C, for the ARM ports */
#pragma once
#include <string.h>
typedef union { unsigned char b[16]; unsigned short w[8]; unsigned int d[4]; unsigned __int64 q[2]; } __m128i;
typedef struct { float f[4]; } __m128;
static __forceinline __m128i _mm_setzero_si128(void) { __m128i r; r.q[0] = r.q[1] = 0; return r; }
static __forceinline __m128i _mm_load_si128(const __m128i *p) { __m128i r; memcpy(&r, p, 16); return r; }
static __forceinline __m128i _mm_loadu_si128(const __m128i *p) { __m128i r; memcpy(&r, p, 16); return r; }
static __forceinline void _mm_store_si128(__m128i *p, __m128i a) { memcpy(p, &a, 16); }
static __forceinline __m128i _mm_set1_epi16(short v) { __m128i r; int i; for (i = 0; i < 8; ++i) r.w[i] = (unsigned short)v; return r; }
static __forceinline __m128i _mm_set1_epi32(int v) { __m128i r; int i; for (i = 0; i < 4; ++i) r.d[i] = (unsigned int)v; return r; }
static __forceinline __m128i _mm_cmpeq_epi16(__m128i a, __m128i b) { __m128i r; int i; for (i = 0; i < 8; ++i) r.w[i] = a.w[i] == b.w[i] ? 0xffff : 0; return r; }
static __forceinline __m128i _mm_cmpeq_epi32(__m128i a, __m128i b) { __m128i r; int i; for (i = 0; i < 4; ++i) r.d[i] = a.d[i] == b.d[i] ? 0xffffffff : 0; return r; }
static __forceinline int _mm_movemask_epi8(__m128i a) { int r = 0, i; for (i = 0; i < 16; ++i) r |= (a.b[i] >> 7) << i; return r; }
static __forceinline __m128 _mm_load1_ps(const float *p) { __m128 r; int i; for (i = 0; i < 4; ++i) r.f[i] = *p; return r; }
static __forceinline __m128 _mm_load_ps(const float *p) { __m128 r; memcpy(&r, p, 16); return r; }
static __forceinline void _mm_store_ps(float *p, __m128 a) { memcpy(p, &a, 16); }
static __forceinline __m128 _mm_div_ps(__m128 a, __m128 b) { int i; for (i = 0; i < 4; ++i) a.f[i] /= b.f[i]; return a; }
