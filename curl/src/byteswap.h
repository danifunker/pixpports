/* byteswap.h: the compiler's own functions, which nghttp2 takes from a later stdlib.h */
#pragma once
unsigned short __cdecl _byteswap_ushort(unsigned short x);
unsigned long __cdecl _byteswap_ulong(unsigned long x);
unsigned __int64 __cdecl _byteswap_uint64(unsigned __int64 x);
