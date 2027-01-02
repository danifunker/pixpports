/* wm.h: in front of every file: what the sources name of Windows Vista, and the headers leave out for XP (_WIN32_WINNT 0x0502) */
#ifdef __cplusplus
#include <windows.h>
#include <commctrl.h>
#if _WIN32_WINNT < 0x0600
#define COPY_FILE_NO_BUFFERING 0x1000 /* (used on Windows Vista and later alone) */
#define LVFIF_TEXT 1
#define LVFIF_STATE 2
#endif
#endif
