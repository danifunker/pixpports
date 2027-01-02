/* pixp.h: in front of every file */
#ifndef _PIXP_H
#define _PIXP_H
#include <emmintrin.h>
/* (of Windows 10) */
#define MEMORY_PARTITION_QUERY_ACCESS 0x0001
#define MEMORY_PARTITION_MODIFY_ACCESS 0x0002
#define MEMORY_PARTITION_ALL_ACCESS 0x001f0003
#ifndef RC_INVOKED
void PixpCpuBrandString(char *text, unsigned size); /* compat.c */
#endif
#endif
