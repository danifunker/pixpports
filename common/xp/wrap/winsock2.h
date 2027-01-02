/* winsock2.h: Windows XP's (which includes windows.h before it has anything of its own), then xpcompat.h */
#ifndef PIXP_WRAP_WINSOCK2_H
#define PIXP_WRAP_WINSOCK2_H
#define PIXP_IN_WINSOCK2
#include_next <winsock2.h>
#undef PIXP_IN_WINSOCK2
#include "../xpcompat.h"
#endif
