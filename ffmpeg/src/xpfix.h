/* xpfix.h: first in every file of FFmpeg, its assembler's too (what Windows XP lacks comes in with windows.h: crt/xp/include/wrap of ruststdwinnt4) */
#ifndef __ASSEMBLER__
#include <nt4c99.h>
#include <math99.h>
#include <inttypes.h>
#include <unistd.h>
#undef access   /* unistd.h's macros, which are names of fields in FFmpeg: oldnames.lib has the functions */
#undef close
#undef dup
#undef dup2
#undef isatty
#undef lseek
#undef read
#undef write
#undef unlink
#undef rmdir
#undef chdir
#undef getcwd
#undef getpid
#undef swab
#ifndef SCNd32
#define SCNi32 "i"
#define SCNd32 "d"
#define SCNu32 "u"
#define SCNx32 "x"
#endif
#ifndef SCNd64
#define SCNi64 "lli"
#define SCNd64 "lld"    /* (for av_sscanf, FFmpeg's own) */
#define SCNu64 "llu"
#define SCNx64 "llx"
#endif
#define WC_ERR_INVALID_CHARS 0      /* (Windows Vista's; XP refuses it) */
typedef long NTSTATUS;
#define CancelIoEx(h, o) closesocket((SOCKET)(h))   /* (udp.c, to end a recvfrom of another thread: on XP only this does) */
#endif
