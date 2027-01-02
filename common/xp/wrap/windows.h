/* windows.h: Windows XP's, and xpcompat.h after it, for sources that are to have it only where they ask for it */
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include_next <windows.h>
#ifndef PIXP_IN_WINSOCK2
#include "../xpcompat.h"
#endif
