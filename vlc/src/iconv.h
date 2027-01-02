/* iconv.h: POSIX's iconv on the code pages of Windows (iconv.c), as much as VLC uses */
#ifndef PIXP_ICONV_H
#define PIXP_ICONV_H
#include <stddef.h>
typedef void *iconv_t;
iconv_t iconv_open(const char *to, const char *from);
size_t iconv(iconv_t cd, const char **in, size_t *inleft, char **out, size_t *outleft);
int iconv_close(iconv_t cd);
#endif
