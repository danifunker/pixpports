/* sys/time.h: MinGW has one, Microsoft's headers have not */
#ifndef PIXP_SYS_TIME_H
#define PIXP_SYS_TIME_H
struct timezone { int tz_minuteswest, tz_dsttime; };
#endif
