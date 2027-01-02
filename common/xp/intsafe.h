/* intsafe.h: for Mbed TLS, which takes no more than ULONG_MAX from it */
#include <limits.h>
#ifndef ULongLongToULong
#define ULongLongToULong(a, r) ((a) > 0xffffffffULL ? (LONG)0x80070216 : (*(r) = (ULONG)(a), 0))
#endif
#ifndef SizeTToULong
#define SizeTToULong ULongLongToULong
#endif
