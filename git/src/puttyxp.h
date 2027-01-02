/* puttyxp.h: before every file of PuTTY: what it takes from a Windows newer than XP SP1 */
#ifndef PUTTYXP_H
#define PUTTYXP_H
#include <xpcompat.h>
#include <commdlg.h>
#include <shellapi.h>
#include <wincrypt.h>
#ifndef PF_ARM_V8_CRYPTO_INSTRUCTIONS_AVAILABLE
#define PF_ARM_V8_CRYPTO_INSTRUCTIONS_AVAILABLE 30
#endif
/* (looked up as it runs; XP SP1 has it in advapi32.dll only, under another name: PuTTY does without) */
#define CRYPTPROTECTMEMORY_BLOCK_SIZE 16
#define CRYPTPROTECTMEMORY_CROSS_PROCESS 1
BOOL WINAPI CryptProtectMemory(void *p, DWORD n, DWORD flags);
#ifndef SCNu64
#define SCNu64 "I64u"
#endif
#endif
