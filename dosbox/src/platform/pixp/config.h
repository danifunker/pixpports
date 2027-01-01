/* config.h of the PiXPSP1 port (32-bit ARM and ARM64, Microsoft C with the pixp SDK), after that of
   src/platform/visualc. */
/* marks the few lines of the sources that are for this port alone */
#define PIXP 1

#define VERSION "SVN r4494"

#define C_DEBUG 0
#define C_HEAVY_DEBUG 0
#define C_DDRAW 1
/* (not in this port: screenshots and recording want libpng and zlib) */
#define C_SSHOT 0
#define C_SRECORD 0
#define C_OPENGL 0
#define C_MODEM 1
#define C_IPX 1
#define C_DIRECTSERIAL 0

#if defined(_M_ARM64)
#define C_TARGETCPU ARMV8LE
#elif defined(_M_ARM)
#define C_TARGETCPU ARMV7LE
#else
#error "the port is for ARM and ARM64"
#endif

/* The recompiling core (core=dynamic). PIXP_NO_DYNREC: a build with the interpreters alone */
#define C_DYNAMIC_X86 0
#ifdef PIXP_NO_DYNREC
#define C_DYNREC 0
#else
#define C_DYNREC 1
#endif

#define C_CORE_INLINE 1
#define C_FPU 1
#define C_FPU_X86 0
/* Both processors load and store words at any address */
#define C_UNALIGNED_MEMORY 1

#define ENVIRON_INCLUDED 1
#define ENVIRON_LINKED 1

#define GCC_ATTRIBUTE(x) /* attribute not supported */
#define GCC_UNLIKELY(x) (x)
#define GCC_LIKELY(x) (x)
#define INLINE __forceinline
#define DB_FASTCALL

typedef double            Real64;
typedef unsigned char     Bit8u;
typedef signed char       Bit8s;
typedef unsigned short    Bit16u;
typedef signed short      Bit16s;
typedef unsigned int      Bit32u;
typedef signed int        Bit32s;
typedef unsigned __int64  Bit64u;
typedef signed __int64    Bit64s;
#define sBit32t
#define sBit64t "I64"
#define sBit32fs(a) sBit32t #a
#define sBit64fs(a) sBit64t #a
/* (as wide as a pointer: long is 32 bits on 64-bit Windows) */
#ifdef _M_ARM64
typedef Bit64u            Bitu;
typedef Bit64s            Bits;
#define sBitfs sBit64fs
#else
typedef Bit32u            Bitu;
typedef Bit32s            Bits;
#define sBitfs sBit32fs
#endif
