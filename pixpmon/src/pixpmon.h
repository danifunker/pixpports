/* pixpmon.h: what the driver pixpmon.sys and the window pixpmon.exe say to each other
   The set of operations and what is told of each follow openprocmon, Copyright (c) 2019 progmboy, MIT licence (LICENSE-openprocmon.txt) */
#ifndef PIXPMON_H
#define PIXPMON_H

#define PM_VERSION 1
#define PM_DEVICE L"\\Device\\PiXPMon"
#define PM_LINK L"\\DosDevices\\PiXPMon"
#define PM_OPEN L"\\\\.\\PiXPMon"

#define PM_IOCTL(n, m) CTL_CODE(FILE_DEVICE_UNKNOWN, 0x900 + (n), m, FILE_ANY_ACCESS)
#define PM_START PM_IOCTL(0, METHOD_BUFFERED)   /* in: PM_SETUP; out: ULONG, the PM_ classes that are on */
#define PM_STOP PM_IOCTL(1, METHOD_BUFFERED)
#define PM_READ PM_IOCTL(2, METHOD_BUFFERED)    /* out: PM_BATCH */
#define PM_DRIVES PM_IOCTL(3, METHOD_BUFFERED)  /* in: ULONG, drives to watch too */

typedef struct { ULONG Version, Classes, Drives; } PM_SETUP;    /* Drives: bit 0 is A: */

#define PM_REGISTRY 1
#define PM_FILE 2
#define PM_PROCESS 4

/* operations */
enum {
    PM_REG_OPEN = 0x100, PM_REG_CREATE, PM_REG_CLOSE, PM_REG_QUERY_VALUE, PM_REG_SET_VALUE, PM_REG_DELETE_VALUE, PM_REG_DELETE_KEY,
    PM_REG_ENUM_KEY, PM_REG_ENUM_VALUE, PM_REG_QUERY_KEY, PM_REG_FLUSH, PM_REG_LOAD, PM_REG_UNLOAD,
    PM_IRP = 0x200,             /* + the IRP_MJ_ code; Minor has the IRP_MN_ */
    PM_FAST = 0x300,            /* + one of these: a call that came without an IRP */
    PM_FAST_READ = 0x300, PM_FAST_WRITE, PM_FAST_QUERY_BASIC, PM_FAST_QUERY_STANDARD, PM_FAST_QUERY_NETWORK, PM_FAST_QUERY_OPEN,
    PM_FAST_LOCK, PM_FAST_UNLOCK, PM_FAST_UNLOCK_ALL, PM_FAST_CONTROL, PM_FAST_MDL_READ, PM_FAST_MDL_WRITE,
    PM_PROC_START = 0x400, PM_PROC_EXIT, PM_PROC_IMAGE
};
#define PM_CLASS(op) ((op) < 0x200 ? PM_REGISTRY : (op) < 0x400 ? PM_FILE : PM_PROCESS)

typedef struct {
    ULONG Size;                 /* of all of it, a multiple of 8 */
    USHORT Op, Minor;
    ULONG Pid, Tid;
    LONGLONG Time;              /* system time, UTC, at the beginning */
    ULONG Duration;             /* microseconds */
    LONG Status;
    ULONG Arg[6];               /* by operation: see describe() in window.c */
    ULONGLONG Offset;
    ULONG Length, Done;         /* bytes asked for, and done (IoStatus.Information) */
    CHAR Image[16];             /* short name of the program */
    USHORT PathBytes, DataBytes;/* the path (UTF-16, no end) and then the data, if any, at Text */
    ULONG Reserved;
    WCHAR Text[1];
} PM_EVENT;
#define PM_HEAD FIELD_OFFSET(PM_EVENT, Text)

typedef struct { ULONG Bytes, Lost, Classes, Reserved; } PM_BATCH;     /* and the events after it; Lost: since the last read */
#endif
