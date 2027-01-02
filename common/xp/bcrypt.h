/* bcrypt.h: the random numbers of bcrypt.dll (Windows Vista) the libraries here call, on Windows XP's RtlGenRandom */
#ifndef PIXP_BCRYPT_H
#define PIXP_BCRYPT_H
#include <windows.h>
#define BCRYPT_USE_SYSTEM_PREFERRED_RNG 2
#define BCRYPT_RNG_ALGORITHM L"RNG"
#define MS_PRIMITIVE_PROVIDER L"Microsoft Primitive Provider"
typedef void *BCRYPT_ALG_HANDLE;
#define BCryptOpenAlgorithmProvider(h, alg, provider, flags) (*(h) = NULL, (LONG)0)     /* (for the numbers only) */
#define BCryptCloseAlgorithmProvider(h, flags) ((LONG)0)
#define BCRYPT_SUCCESS(s) ((s) >= 0)
LONG BCryptGenRandom(void *alg, unsigned char *buf, ULONG n, ULONG flags);
#endif
