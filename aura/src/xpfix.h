/* xpfix.h: first in every file of Aura */
#ifndef PIXP_XPFIX_H
#define PIXP_XPFIX_H
#include <intrin.h>     /* (before the headers of XP, which define some of its names as macros) */
#include <nt4c99.h>
#include <sal.h>
#include <math.h>
#include <time.h>
#include <float.h>
#include <string.h>
#include <xpcrt.h>
#include <math99.h>
#include <limits.h>
#define signbit(x) __builtin_signbit((double)(x))
#undef OVERFLOW   /* (math.h's, for matherr) */
#undef UNDERFLOW
#undef DOMAIN
#define MBEDTLS_CONFIG_FILE "aura_mbedtls_config.h"
#define TF_PSA_CRYPTO_CONFIG_FILE "aura_crypto_config.h"
#ifndef S_ISDIR
#define S_ISDIR(m) (((m) & _S_IFMT) == _S_IFDIR)
#endif
#endif
