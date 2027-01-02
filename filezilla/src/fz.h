/* fz.h: in front of every C++ file of wxWidgets and FileZilla: what configure would have found out */
#ifndef PIXP_FZ_H
#define PIXP_FZ_H
#include <stddef.h>
#ifndef _SSIZE_T_DEFINED
#define _SSIZE_T_DEFINED
typedef ptrdiff_t ssize_t;
#endif
/* times of GnuTLS, which is built with the C library of the ports: 32 bits on ARM, where Microsoft's headers say 64 */
#ifdef _M_ARM
#define GNUTLS_TIME(t) ((time_t)(long)(t))
#else
#define GNUTLS_TIME(t) (t)
#endif
/* (dbghelp.dll knows no stacks of ARM programs) */
#define wxUSE_DBGHELP 0
#define PACKAGE "filezilla"
#define PACKAGE_NAME "FileZilla"
#define PACKAGE_VERSION "3.9.0.5"
#define PACKAGE_STRING "FileZilla 3.9.0.5"
#define PACKAGE_BUGREPORT ""
#define USED_BUILD "x86_64-pc-linux-gnu"
#define USED_COMPILER "Microsoft C"
#define USED_CXXFLAGS ""
#ifdef _M_ARM64
#define USED_HOST "aarch64-pixp"
#else
#define USED_HOST "arm-pixp"
#endif
/* (the update offered would be one for x86, and newer Windows) */
#define FZ_MANUALUPDATECHECK 0
#define FZ_AUTOUPDATECHECK 0
#endif
