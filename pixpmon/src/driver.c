/* driver.c: pixpmon.sys, which tells pixpmon.exe of the use of the registry, of files and of processes, on Windows XP
   Three sources:
   - the registry: while it is on, the entries of the registry's services in the kernel's table of services are of this driver,
     as in the old RegMon: XP's own CmRegisterCallback tells neither whether a call succeeded nor the whole name of a key that
     is not there. The table is as it was again when the watching ends.
   - files: a device of this driver over the file system of each disk. Such a device cannot be taken away safely, so the driver
     stays until Windows is started again; when it is off, requests only pass through.
   - processes and images: the kernel's notifications.
   Part of pixpports, MIT licence. The operations follow openprocmon, Copyright (c) 2019 progmboy, MIT licence. */
#include <ntddk.h>
#include "pixpmon.h"

/* (of ntifs.h, which the DDK of XP has not) */
typedef struct _OBJECT_NAME_INFORMATION_ { UNICODE_STRING Name; } NAME_INFO;
NTKERNELAPI NTSTATUS ObQueryNameString(PVOID, NAME_INFO *, ULONG, PULONG);
NTKERNELAPI PDEVICE_OBJECT IoGetDeviceAttachmentBaseRef(PDEVICE_OBJECT);
NTKERNELAPI NTSTATUS IoAttachDeviceToDeviceStackSafe(PDEVICE_OBJECT, PDEVICE_OBJECT, PDEVICE_OBJECT *);
NTKERNELAPI UCHAR *PsGetProcessImageFileName(PEPROCESS);
NTKERNELAPI NTSTATUS PsLookupProcessByProcessId(HANDLE, PEPROCESS *);
NTKERNELAPI BOOLEAN SeSinglePrivilegeCheck(LUID, KPROCESSOR_MODE);
NTSYSAPI NTSTATUS NTAPI ZwLoadKey(POBJECT_ATTRIBUTES, POBJECT_ATTRIBUTES);
NTSYSAPI NTSTATUS NTAPI ZwUnloadKey(POBJECT_ATTRIBUTES);
typedef struct { PULONG_PTR Base; PULONG Count; ULONG Limit; PUCHAR Number; } SERVICES;
extern __declspec(dllimport) SERVICES KeServiceDescriptorTable[];
typedef struct { BOOLEAN Replace; HANDLE Root; ULONG NameBytes; WCHAR Name[1]; } RENAME_INFO;
#ifndef FILE_OPEN_BY_FILE_ID
#define FILE_OPEN_BY_FILE_ID 0x2000
#endif

#define TAG 'MxiP'
#define PATH_MAX 2048           /* bytes of a name that are kept */
#define DATA_MAX 512
#define KEEP_MAX (6 * 1024 * 1024)
#define BUCKETS 256

typedef struct _DEVICE { PDEVICE_OBJECT Next, Base; WCHAR Letter; } DEVICE;     /* extension of a device over a file system */
typedef struct _ITEM { LIST_ENTRY Link; LARGE_INTEGER Begin; PFILE_OBJECT Remember; PM_EVENT E; } ITEM;
typedef struct _NAMED { struct _NAMED *Next; PFILE_OBJECT File; USHORT Bytes; WCHAR Name[1]; } NAMED;

static PDRIVER_OBJECT Driver;
static PDEVICE_OBJECT Control;
static volatile LONG Classes;           /* that are on */
static HANDLE Reader;                   /* the process of the window: not told of */
static KSPIN_LOCK Lock, NameLock;
static LIST_ENTRY Items;
static ULONG Kept, Lost;
static NAMED *Names[BUCKETS];
static BOOLEAN Notified;
static FAST_IO_DISPATCH Fast;

/* ------------------------------------------------------------------------------------------------ events */
static BOOLEAN on(ULONG class) { return (Classes & class) && PsGetCurrentProcessId() != Reader; }

static ITEM *new_item(USHORT op, ULONG room)
{
    ITEM *i; LARGE_INTEGER t;
    if (Kept > KEEP_MAX) { InterlockedIncrement((PLONG)&Lost); return NULL; }
    i = ExAllocatePoolWithTag(NonPagedPool, FIELD_OFFSET(ITEM, E) + PM_HEAD + room + 8, TAG);
    if (!i) { InterlockedIncrement((PLONG)&Lost); return NULL; }
    RtlZeroMemory(i, FIELD_OFFSET(ITEM, E) + PM_HEAD);
    i->E.Op = op; i->E.Pid = (ULONG)(ULONG_PTR)PsGetCurrentProcessId(); i->E.Tid = (ULONG)(ULONG_PTR)PsGetCurrentThreadId();
    RtlCopyMemory(i->E.Image, PsGetProcessImageFileName(PsGetCurrentProcess()), 15);
    KeQuerySystemTime(&t); i->E.Time = t.QuadPart;
    i->Begin = KeQueryPerformanceCounter(NULL);
    return i;
}

/* (at any IRQL up to DISPATCH_LEVEL) */
static void send(ITEM *i)
{
    LARGE_INTEGER f, n = KeQueryPerformanceCounter(&f); KIRQL q; LONGLONG d = n.QuadPart - i->Begin.QuadPart;
    i->E.Duration = f.QuadPart && d > 0 ? (d > 0x7FFFFFFFFFFFF / 1000 ? 0xFFFFFFFF : (ULONG)(d * 1000000 / f.QuadPart)) : 0;
    i->E.Size = (PM_HEAD + i->E.PathBytes + i->E.DataBytes + 7) & ~7;
    KeAcquireSpinLock(&Lock, &q);
    if (Classes) { InsertTailList(&Items, &i->Link); Kept += i->E.Size; i = NULL; }
    KeReleaseSpinLock(&Lock, q);
    if (i) ExFreePoolWithTag(i, TAG);
}

static void add_path(PM_EVENT *e, const void *s, ULONG bytes)
{
    if (e->PathBytes + bytes > PATH_MAX) bytes = PATH_MAX - e->PathBytes;
    bytes &= ~1;
    RtlCopyMemory((char *)e->Text + e->PathBytes, s, bytes); e->PathBytes = (USHORT)(e->PathBytes + bytes);
}
static void add_data(PM_EVENT *e, const void *s, ULONG bytes)
{
    if (bytes > DATA_MAX) bytes = DATA_MAX;
    RtlCopyMemory((char *)e->Text + e->PathBytes, s, bytes); e->DataBytes = (USHORT)bytes;
}

static void drop_all(void)
{
    KIRQL q; LIST_ENTRY *l;
    for (;;) {
        KeAcquireSpinLock(&Lock, &q);
        l = IsListEmpty(&Items) ? NULL : RemoveHeadList(&Items);
        if (!l) Kept = Lost = 0;
        KeReleaseSpinLock(&Lock, q);
        if (!l) return;
        ExFreePoolWithTag(CONTAINING_RECORD(l, ITEM, Link), TAG);
    }
}

static ULONG read_all(PM_BATCH *b, ULONG room)
{
    KIRQL q; char *to = (char *)(b + 1); ULONG left = room - sizeof *b;
    b->Bytes = 0; b->Classes = Classes; b->Reserved = 0;
    for (;;) {
        ITEM *i = NULL;
        KeAcquireSpinLock(&Lock, &q);
        if (!IsListEmpty(&Items)) {
            i = CONTAINING_RECORD(Items.Flink, ITEM, Link);
            if (i->E.Size > left) i = NULL; else { RemoveHeadList(&Items); Kept -= i->E.Size; }
        }
        if (!i) { b->Lost = Lost; Lost = 0; }
        KeReleaseSpinLock(&Lock, q);
        if (!i) return sizeof *b + b->Bytes;
        RtlCopyMemory(to, &i->E, i->E.Size); to += i->E.Size; left -= i->E.Size; b->Bytes += i->E.Size;
        ExFreePoolWithTag(i, TAG);
    }
}

/* ------------------------------------------------------------------------------------------------ registry */
enum { H_OPEN, H_CREATE, H_CLOSE, H_QUERYV, H_SETV, H_DELV, H_DELK, H_ENUMK, H_ENUMV, H_QUERYK, H_FLUSH, H_LOAD, H_UNLOAD, H_ALL };
static ULONG_PTR Was[H_ALL];            /* the kernel's own services, by H_ */
static PULONG_PTR Table;                /* the table of services, where it can be written to */
static PMDL TableMdl;
static ULONG Number[H_ALL];
static BOOLEAN Hooked;
static POBJECT_TYPE KeyType;

static BOOLEAN user_range(const void *p, ULONG_PTR n)
{
    return ExGetPreviousMode() == KernelMode || ((ULONG_PTR)p < (ULONG_PTR)MM_USER_PROBE_ADDRESS && n <= (ULONG_PTR)MM_USER_PROBE_ADDRESS - (ULONG_PTR)p);
}

/* name of a key by its handle, put to the path */
static BOOLEAN key_name(PM_EVENT *e, HANDLE h)
{
    PVOID o; NAME_INFO *n; ULONG got; BOOLEAN ok = FALSE;
    /* (a handle of no key would give a name too: the object is asked for only its name) */
    if (!NT_SUCCESS(ObReferenceObjectByHandle(h, 0, NULL, ExGetPreviousMode(), &o, NULL))) return FALSE;
    n = ExAllocatePoolWithTag(PagedPool, PATH_MAX + sizeof *n, TAG);
    if (n) {
        if (NT_SUCCESS(ObQueryNameString(o, n, PATH_MAX + sizeof *n, &got)) && n->Name.Buffer && n->Name.Length) { add_path(e, n->Name.Buffer, n->Name.Length); ok = TRUE; }
        ExFreePoolWithTag(n, TAG);
    }
    ObDereferenceObject(o);
    return ok;
}

/* the name in an UNICODE_STRING of the caller, after a backslash if there is a path already */
static void add_string(PM_EVENT *e, PUNICODE_STRING s, BOOLEAN slash)
{
    __try {
        UNICODE_STRING u;
        if (!s || !user_range(s, sizeof *s)) __leave;
        u = *s;
        if (!u.Length || !u.Buffer || !user_range(u.Buffer, u.Length)) __leave;
        if (slash && e->PathBytes && *u.Buffer != '\\') add_path(e, L"\\", 2);
        add_path(e, u.Buffer, u.Length);
    } __except (EXCEPTION_EXECUTE_HANDLER) { }
}
static void attributes_name(PM_EVENT *e, POBJECT_ATTRIBUTES a)
{
    __try {
        HANDLE root; PUNICODE_STRING n;
        if (!a || !user_range(a, sizeof *a)) __leave;
        root = a->RootDirectory; n = a->ObjectName;
        if (root) key_name(e, root);
        add_string(e, n, TRUE);
    } __except (EXCEPTION_EXECUTE_HANDLER) { }
}
static ITEM *reg_item(USHORT op) { return on(PM_REGISTRY) && KeGetCurrentIrql() == PASSIVE_LEVEL ? new_item(op, PATH_MAX + DATA_MAX) : NULL; }
static NTSTATUS reg_done(ITEM *i, NTSTATUS s) { if (i) { i->E.Status = s; send(i); } return s; }

typedef NTSTATUS (NTAPI *F_OPEN)(PHANDLE, ACCESS_MASK, POBJECT_ATTRIBUTES);
static NTSTATUS NTAPI my_open(PHANDLE h, ACCESS_MASK m, POBJECT_ATTRIBUTES a)
{
    ITEM *i = reg_item(PM_REG_OPEN); NTSTATUS s;
    if (i) { i->E.Arg[0] = m; attributes_name(&i->E, a); i->Begin = KeQueryPerformanceCounter(NULL); }
    s = ((F_OPEN)Was[H_OPEN])(h, m, a);
    return reg_done(i, s);
}
typedef NTSTATUS (NTAPI *F_CREATE)(PHANDLE, ACCESS_MASK, POBJECT_ATTRIBUTES, ULONG, PUNICODE_STRING, ULONG, PULONG);
static NTSTATUS NTAPI my_create(PHANDLE h, ACCESS_MASK m, POBJECT_ATTRIBUTES a, ULONG t, PUNICODE_STRING c, ULONG o, PULONG d)
{
    ITEM *i = reg_item(PM_REG_CREATE); NTSTATUS s;
    if (i) { i->E.Arg[0] = m; i->E.Arg[1] = o; attributes_name(&i->E, a); i->Begin = KeQueryPerformanceCounter(NULL); }
    s = ((F_CREATE)Was[H_CREATE])(h, m, a, t, c, o, d);
    if (i && NT_SUCCESS(s) && d) __try { if (user_range(d, 4)) i->E.Arg[2] = *d; } __except (EXCEPTION_EXECUTE_HANDLER) { }
    return reg_done(i, s);
}
typedef NTSTATUS (NTAPI *F_CLOSE)(HANDLE);
static NTSTATUS NTAPI my_close(HANDLE h)
{
    /* (handles of all kinds come here: told of only if it is a key's) */
    ITEM *i = NULL; NTSTATUS s; PVOID o;
    if (KeyType && h && on(PM_REGISTRY) && KeGetCurrentIrql() == PASSIVE_LEVEL && NT_SUCCESS(ObReferenceObjectByHandle(h, 0, KeyType, ExGetPreviousMode(), &o, NULL))) {
        ObDereferenceObject(o);
        if ((i = reg_item(PM_REG_CLOSE)) != NULL) { key_name(&i->E, h); i->Begin = KeQueryPerformanceCounter(NULL); }
    }
    s = ((F_CLOSE)Was[H_CLOSE])(h);
    return reg_done(i, s);
}
/* type and data of a value as the caller gets them: Arg[1] the class, Arg[2] the type, Length the bytes */
static void value_data(PM_EVENT *e, ULONG class, const ULONG *v, ULONG n)
{
    ULONG type = 0, at = 0, bytes = 0;
    __try {
        if (!v || !user_range(v, n)) __leave;
        if (class == KeyValuePartialInformation && n >= 12) { type = v[1]; bytes = v[2]; at = 12; }
        else if (class == KeyValueFullInformation && n >= 20) { type = v[1]; at = v[2]; bytes = v[3]; }
        else if (class == KeyValueBasicInformation && n >= 12) { e->Arg[2] = v[1]; e->Arg[3] = 1; __leave; }
        else __leave;
        e->Arg[2] = type; e->Arg[3] = 1; e->Length = bytes;
        if (at > n) at = n;
        if (bytes > n - at) bytes = n - at;
        add_data(e, (const char *)v + at, bytes);
    } __except (EXCEPTION_EXECUTE_HANDLER) { e->DataBytes = 0; }
}
typedef NTSTATUS (NTAPI *F_QUERYV)(HANDLE, PUNICODE_STRING, ULONG, PVOID, ULONG, PULONG);
static NTSTATUS NTAPI my_queryv(HANDLE h, PUNICODE_STRING n, ULONG c, PVOID v, ULONG l, PULONG r)
{
    ITEM *i = reg_item(PM_REG_QUERY_VALUE); NTSTATUS s = ((F_QUERYV)Was[H_QUERYV])(h, n, c, v, l, r);
    if (i) {
        LARGE_INTEGER b = KeQueryPerformanceCounter(NULL); b.QuadPart -= i->Begin.QuadPart;
        key_name(&i->E, h); add_path(&i->E, L"\\", 2); add_string(&i->E, n, FALSE); i->E.Arg[1] = c;
        if (NT_SUCCESS(s)) value_data(&i->E, c, v, l);
        i->Begin.QuadPart = KeQueryPerformanceCounter(NULL).QuadPart - b.QuadPart;
    }
    return reg_done(i, s);
}
typedef NTSTATUS (NTAPI *F_SETV)(HANDLE, PUNICODE_STRING, ULONG, ULONG, PVOID, ULONG);
static NTSTATUS NTAPI my_setv(HANDLE h, PUNICODE_STRING n, ULONG x, ULONG t, PVOID v, ULONG l)
{
    ITEM *i = reg_item(PM_REG_SET_VALUE); NTSTATUS s;
    if (i) {
        key_name(&i->E, h); add_path(&i->E, L"\\", 2); add_string(&i->E, n, FALSE);
        i->E.Arg[2] = t; i->E.Arg[3] = 1; i->E.Length = l;
        __try { if (v && l && user_range(v, l)) add_data(&i->E, v, l); } __except (EXCEPTION_EXECUTE_HANDLER) { i->E.DataBytes = 0; }
        i->Begin = KeQueryPerformanceCounter(NULL);
    }
    s = ((F_SETV)Was[H_SETV])(h, n, x, t, v, l);
    return reg_done(i, s);
}
typedef NTSTATUS (NTAPI *F_DELV)(HANDLE, PUNICODE_STRING);
static NTSTATUS NTAPI my_delv(HANDLE h, PUNICODE_STRING n)
{
    ITEM *i = reg_item(PM_REG_DELETE_VALUE); NTSTATUS s;
    if (i) { key_name(&i->E, h); add_path(&i->E, L"\\", 2); add_string(&i->E, n, FALSE); i->Begin = KeQueryPerformanceCounter(NULL); }
    s = ((F_DELV)Was[H_DELV])(h, n);
    return reg_done(i, s);
}
static NTSTATUS NTAPI my_delk(HANDLE h)
{
    ITEM *i = reg_item(PM_REG_DELETE_KEY); NTSTATUS s;
    if (i) { key_name(&i->E, h); i->Begin = KeQueryPerformanceCounter(NULL); }
    s = ((F_CLOSE)Was[H_DELK])(h);
    return reg_done(i, s);
}
static NTSTATUS NTAPI my_flush(HANDLE h)
{
    ITEM *i = reg_item(PM_REG_FLUSH); NTSTATUS s;
    if (i) { key_name(&i->E, h); i->Begin = KeQueryPerformanceCounter(NULL); }
    s = ((F_CLOSE)Was[H_FLUSH])(h);
    return reg_done(i, s);
}
typedef NTSTATUS (NTAPI *F_ENUM)(HANDLE, ULONG, ULONG, PVOID, ULONG, PULONG);
/* name of what was enumerated, as data: it begins at `at`, its length in bytes at `len` */
static void enum_name(PM_EVENT *e, const char *v, ULONG l, ULONG len, ULONG at)
{
    __try { ULONG n; if (l < at || !user_range(v, l)) __leave; n = *(const ULONG *)(v + len); add_data(e, v + at, n < l - at ? n : l - at); } __except (EXCEPTION_EXECUTE_HANDLER) { e->DataBytes = 0; }
}
static NTSTATUS NTAPI my_enumk(HANDLE h, ULONG x, ULONG c, PVOID v, ULONG l, PULONG r)
{
    ITEM *i = reg_item(PM_REG_ENUM_KEY); NTSTATUS s;
    if (i) { key_name(&i->E, h); i->E.Arg[0] = x; i->E.Arg[1] = c; i->Begin = KeQueryPerformanceCounter(NULL); }
    s = ((F_ENUM)Was[H_ENUMK])(h, x, c, v, l, r);
    if (i && NT_SUCCESS(s)) { if (c == KeyBasicInformation) enum_name(&i->E, v, l, 12, 16); else if (c == KeyNodeInformation) enum_name(&i->E, v, l, 20, 24); }
    return reg_done(i, s);
}
static NTSTATUS NTAPI my_enumv(HANDLE h, ULONG x, ULONG c, PVOID v, ULONG l, PULONG r)
{
    ITEM *i = reg_item(PM_REG_ENUM_VALUE); NTSTATUS s;
    if (i) { key_name(&i->E, h); i->E.Arg[0] = x; i->E.Arg[1] = c; i->Begin = KeQueryPerformanceCounter(NULL); }
    s = ((F_ENUM)Was[H_ENUMV])(h, x, c, v, l, r);
    if (i && NT_SUCCESS(s)) { if (c == KeyValueBasicInformation) enum_name(&i->E, v, l, 8, 12); else if (c == KeyValueFullInformation) enum_name(&i->E, v, l, 16, 20); }
    return reg_done(i, s);
}
typedef NTSTATUS (NTAPI *F_QUERYK)(HANDLE, ULONG, PVOID, ULONG, PULONG);
static NTSTATUS NTAPI my_queryk(HANDLE h, ULONG c, PVOID v, ULONG l, PULONG r)
{
    ITEM *i = reg_item(PM_REG_QUERY_KEY); NTSTATUS s;
    if (i) { key_name(&i->E, h); i->E.Arg[1] = c; i->Begin = KeQueryPerformanceCounter(NULL); }
    s = ((F_QUERYK)Was[H_QUERYK])(h, c, v, l, r);
    return reg_done(i, s);
}
typedef NTSTATUS (NTAPI *F_LOAD)(POBJECT_ATTRIBUTES, POBJECT_ATTRIBUTES);
static NTSTATUS NTAPI my_load(POBJECT_ATTRIBUTES k, POBJECT_ATTRIBUTES f)
{
    ITEM *i = reg_item(PM_REG_LOAD); NTSTATUS s;
    if (i) { attributes_name(&i->E, k); i->Begin = KeQueryPerformanceCounter(NULL); }
    s = ((F_LOAD)Was[H_LOAD])(k, f);
    return reg_done(i, s);
}
typedef NTSTATUS (NTAPI *F_UNLOAD)(POBJECT_ATTRIBUTES);
static NTSTATUS NTAPI my_unload(POBJECT_ATTRIBUTES k)
{
    ITEM *i = reg_item(PM_REG_UNLOAD); NTSTATUS s;
    if (i) { attributes_name(&i->E, k); i->Begin = KeQueryPerformanceCounter(NULL); }
    s = ((F_UNLOAD)Was[H_UNLOAD])(k);
    return reg_done(i, s);
}

/* number of a service: the kernel's Zw function begins by putting it in r12 (ARM) or x16 (ARM64); -1: not so */
static LONG number_of(PVOID zw)
{
#if defined(_ARM64_)
    ULONG w = *(ULONG *)zw;
    return (w & 0xFFE0001F) == 0xD2800010 ? (LONG)(w >> 5 & 0xFFFF) : -1;
#else
    USHORT *h = (USHORT *)((ULONG_PTR)zw & ~1);
    if ((h[0] & 0xFBF0) != 0xF240 || (h[1] & 0x8F00) != 0x0C00) return -1;
    return (h[0] & 15) << 12 | (h[0] >> 10 & 1) << 11 | (h[1] >> 12 & 7) << 8 | (h[1] & 255);
#endif
}

/* the object type of keys, which the kernel does not export: read from the header of a key's object, and tried */
static void find_key_type(void)
{
    UNICODE_STRING u; OBJECT_ATTRIBUTES a; HANDLE h; PVOID o, t = NULL, again; BOOLEAN is_key, is_event; HANDLE e;
    RtlInitUnicodeString(&u, L"\\Registry\\Machine"); InitializeObjectAttributes(&a, &u, OBJ_CASE_INSENSITIVE, NULL, NULL);
    if (!NT_SUCCESS(ZwOpenKey(&h, KEY_READ, &a))) return;
    if (NT_SUCCESS(ObReferenceObjectByHandle(h, 0, NULL, KernelMode, &o, NULL))) { t = ((PVOID *)o)[-4]; ObDereferenceObject(o); }   /* (XP's OBJECT_HEADER) */
    is_key = t && NT_SUCCESS(ObReferenceObjectByHandle(h, 0, t, KernelMode, &again, NULL));
    if (is_key) ObDereferenceObject(again);
    ZwClose(h);
    if (!is_key) return;
    InitializeObjectAttributes(&a, NULL, 0, NULL, NULL);
    if (!NT_SUCCESS(ZwCreateEvent(&e, EVENT_ALL_ACCESS, &a, NotificationEvent, FALSE))) return;
    is_event = NT_SUCCESS(ObReferenceObjectByHandle(e, 0, t, KernelMode, &again, NULL));
    if (is_event) ObDereferenceObject(again);
    ZwClose(e);
    if (!is_event) KeyType = t;
}

static BOOLEAN hook(void)
{
    static const PVOID mine[H_ALL] = { my_open, my_create, my_close, my_queryv, my_setv, my_delv, my_delk, my_enumk, my_enumv, my_queryk, my_flush, my_load, my_unload };
    PVOID zw[H_ALL]; SERVICES *d = KeServiceDescriptorTable; int k;
    if (Hooked) return TRUE;
    if (!KeyType) find_key_type();
    zw[H_OPEN] = ZwOpenKey; zw[H_CREATE] = ZwCreateKey; zw[H_CLOSE] = ZwClose; zw[H_QUERYV] = ZwQueryValueKey; zw[H_SETV] = ZwSetValueKey; zw[H_DELV] = ZwDeleteValueKey;
    zw[H_DELK] = ZwDeleteKey; zw[H_ENUMK] = ZwEnumerateKey; zw[H_ENUMV] = ZwEnumerateValueKey; zw[H_QUERYK] = ZwQueryKey; zw[H_FLUSH] = ZwFlushKey; zw[H_LOAD] = ZwLoadKey; zw[H_UNLOAD] = ZwUnloadKey;
    if (!Table) {
        for (k = 0; k < H_ALL; k++) { LONG n = number_of(zw[k]); if (n < 0 || (ULONG)n >= d->Limit) return FALSE; Number[k] = n; }
        TableMdl = IoAllocateMdl(d->Base, d->Limit * sizeof(ULONG_PTR), FALSE, FALSE, NULL);
        if (!TableMdl) return FALSE;
        MmBuildMdlForNonPagedPool(TableMdl);
        Table = MmMapLockedPagesSpecifyCache(TableMdl, KernelMode, MmCached, NULL, FALSE, NormalPagePriority);
        if (!Table) { IoFreeMdl(TableMdl); return FALSE; }
        for (k = 0; k < H_ALL; k++) Was[k] = Table[Number[k]];
    }
    for (k = 0; k < H_ALL; k++) InterlockedExchangePointer((PVOID *)&Table[Number[k]], mine[k]);
    Hooked = TRUE;
    return TRUE;
}
static void unhook(void)
{
    int k;
    if (Hooked) for (k = 0; k < H_ALL; k++) InterlockedExchangePointer((PVOID *)&Table[Number[k]], (PVOID)Was[k]);
    Hooked = FALSE;
}

/* ------------------------------------------------------------------------------------------------ names of files
   (the name in a file object is as it was given: one relative to another file is kept here whole, from its opening to its closing) */
static ULONG bucket(PFILE_OBJECT f) { return (ULONG)((ULONG_PTR)f >> 5 ^ (ULONG_PTR)f >> 13) % BUCKETS; }
static void name_forget(PFILE_OBJECT f)
{
    KIRQL q; NAMED **p, *n = NULL;
    if (!Names[bucket(f)]) return;
    KeAcquireSpinLock(&NameLock, &q);
    for (p = &Names[bucket(f)]; *p; p = &(*p)->Next) if ((*p)->File == f) { n = *p; *p = n->Next; break; }
    KeReleaseSpinLock(&NameLock, q);
    if (n) ExFreePoolWithTag(n, TAG);
}
static void name_keep(PFILE_OBJECT f, const WCHAR *s, USHORT bytes)
{
    KIRQL q; NAMED *n = ExAllocatePoolWithTag(NonPagedPool, FIELD_OFFSET(NAMED, Name) + bytes + 2, TAG);
    if (!n) return;
    name_forget(f);
    n->File = f; n->Bytes = bytes; RtlCopyMemory(n->Name, s, bytes);
    KeAcquireSpinLock(&NameLock, &q); n->Next = Names[bucket(f)]; Names[bucket(f)] = n; KeReleaseSpinLock(&NameLock, q);
}
static BOOLEAN name_find(PM_EVENT *e, PFILE_OBJECT f)
{
    KIRQL q; NAMED *n;
    if (!Names[bucket(f)]) return FALSE;
    KeAcquireSpinLock(&NameLock, &q);
    for (n = Names[bucket(f)]; n; n = n->Next) if (n->File == f) { add_path(e, n->Name, n->Bytes); break; }
    KeReleaseSpinLock(&NameLock, q);
    return n != NULL;
}
/* path of a file, without the drive (IRQL below DISPATCH_LEVEL: names of file objects may be paged out) */
static void file_path(PM_EVENT *e, PFILE_OBJECT f)
{
    if (!f || name_find(e, f)) return;
    __try { if (f->FileName.Buffer && f->FileName.Length) add_path(e, f->FileName.Buffer, f->FileName.Length); } __except (EXCEPTION_EXECUTE_HANDLER) { }
}

/* ------------------------------------------------------------------------------------------------ files */
static ITEM *file_item(DEVICE *x, USHORT op, PFILE_OBJECT f)
{
    ITEM *i = new_item(op, PATH_MAX + DATA_MAX);
    if (i) { WCHAR d[2]; d[0] = x->Letter; d[1] = ':'; add_path(&i->E, d, 4); file_path(&i->E, f); }
    return i;
}

static NTSTATUS done(PDEVICE_OBJECT dev, PIRP irp, PVOID context)
{
    ITEM *i = context;
    UNREFERENCED_PARAMETER(dev);
    if (irp->PendingReturned) IoMarkIrpPending(irp);
    i->E.Status = irp->IoStatus.Status; i->E.Done = (ULONG)irp->IoStatus.Information;
    if (i->Remember && NT_SUCCESS(irp->IoStatus.Status) && irp->IoStatus.Status != STATUS_REPARSE) name_keep(i->Remember, i->E.Text + 2, (USHORT)(i->E.PathBytes - 4));
    if (i->E.Op) send(i); else ExFreePoolWithTag(i, TAG);
    return STATUS_SUCCESS;
}

static NTSTATUS pass(DEVICE *x, PIRP irp) { IoSkipCurrentIrpStackLocation(irp); return IoCallDriver(x->Next, irp); }

static NTSTATUS filter(PDEVICE_OBJECT dev, PIRP irp)
{
    DEVICE *x = dev->DeviceExtension; PIO_STACK_LOCATION s = IoGetCurrentIrpStackLocation(irp); PFILE_OBJECT f = s->FileObject;
    ITEM *i = NULL; PM_EVENT *e; BOOLEAN watch = on(PM_FILE), related;

    if (s->MajorFunction == IRP_MJ_CLOSE) { if (f) name_forget(f); return pass(x, irp); }
    if ((irp->Flags & (IRP_PAGING_IO | IRP_SYNCHRONOUS_PAGING_IO)) || KeGetCurrentIrql() > APC_LEVEL || !f) return pass(x, irp);
    related = s->MajorFunction == IRP_MJ_CREATE && f->RelatedFileObject;
    if (!watch && !related) return pass(x, irp);

    i = new_item((USHORT)(PM_IRP + s->MajorFunction), PATH_MAX + DATA_MAX);
    if (!i) return pass(x, irp);
    e = &i->E; e->Minor = s->MinorFunction;
    { WCHAR d[2]; d[0] = x->Letter; d[1] = ':'; add_path(e, d, 4); }
    if (related) {
        file_path(e, f->RelatedFileObject);
        if (f->FileName.Length) {
            if (e->PathBytes > 4 && e->Text[e->PathBytes / 2 - 1] != '\\' && !(s->Parameters.Create.Options & FILE_OPEN_BY_FILE_ID)) add_path(e, L"\\", 2);
            if (s->Parameters.Create.Options & FILE_OPEN_BY_FILE_ID) add_path(e, L" (by number)", 24); else add_path(e, f->FileName.Buffer, f->FileName.Length);
        }
        i->Remember = f;
        if (!watch) e->Op = 0;
    } else if (s->MajorFunction == IRP_MJ_CREATE && (s->Parameters.Create.Options & FILE_OPEN_BY_FILE_ID)) add_path(e, L"\\(by number)", 24);
    else file_path(e, f);

    if (watch) switch (s->MajorFunction) {
    case IRP_MJ_CREATE:
        e->Arg[0] = s->Parameters.Create.SecurityContext ? s->Parameters.Create.SecurityContext->DesiredAccess : 0;
        e->Arg[1] = s->Parameters.Create.Options; e->Arg[2] = s->Parameters.Create.ShareAccess; e->Arg[3] = s->Parameters.Create.FileAttributes; break;
    case IRP_MJ_READ: e->Offset = s->Parameters.Read.ByteOffset.QuadPart; e->Length = s->Parameters.Read.Length; e->Arg[0] = irp->Flags; break;
    case IRP_MJ_WRITE: e->Offset = s->Parameters.Write.ByteOffset.QuadPart; e->Length = s->Parameters.Write.Length; e->Arg[0] = irp->Flags; break;
    case IRP_MJ_QUERY_INFORMATION: e->Arg[0] = s->Parameters.QueryFile.FileInformationClass; break;
    case IRP_MJ_QUERY_VOLUME_INFORMATION: case IRP_MJ_SET_VOLUME_INFORMATION: e->Arg[0] = s->Parameters.QueryVolume.FsInformationClass; break;
    case IRP_MJ_SET_INFORMATION: {
        PVOID b = irp->AssociatedIrp.SystemBuffer; ULONG n = s->Parameters.SetFile.Length;
        e->Arg[0] = s->Parameters.SetFile.FileInformationClass;
        if (b) switch (e->Arg[0]) {
        case FileRenameInformation: case FileLinkInformation: {
            RENAME_INFO *r = b; ULONG at = FIELD_OFFSET(RENAME_INFO, Name);
            if (n > at) { e->Arg[1] = r->Replace; add_data(e, r->Name, r->NameBytes < n - at ? r->NameBytes : n - at); }
            break; }
        case FileDispositionInformation: if (n) e->Arg[1] = *(UCHAR *)b; break;
        case FileEndOfFileInformation: case FileAllocationInformation: case FilePositionInformation: if (n >= 8) e->Offset = *(ULONGLONG UNALIGNED *)b; break;
        case FileBasicInformation: if (n >= 36) e->Arg[1] = ((ULONG *)b)[8]; break;
        } break; }
    case IRP_MJ_DIRECTORY_CONTROL:
        if (s->MinorFunction == IRP_MN_QUERY_DIRECTORY) {
            struct { ULONG Length; PUNICODE_STRING Name; ULONG Class; ULONG POINTER_ALIGNMENT Index; } *q = (PVOID)&s->Parameters;
            e->Length = q->Length; e->Arg[0] = q->Class;
            __try { if (q->Name && q->Name->Length) add_data(e, q->Name->Buffer, q->Name->Length); } __except (EXCEPTION_EXECUTE_HANDLER) { e->DataBytes = 0; }
        } else e->Arg[1] = ((ULONG *)&s->Parameters)[sizeof(PVOID) / 4];
        break;
    case IRP_MJ_FILE_SYSTEM_CONTROL: case IRP_MJ_DEVICE_CONTROL: e->Arg[0] = s->Parameters.DeviceIoControl.IoControlCode; break;
    case IRP_MJ_LOCK_CONTROL: {
        struct { PLARGE_INTEGER Length; ULONG POINTER_ALIGNMENT Key; LARGE_INTEGER Offset; } *q = (PVOID)&s->Parameters;
        e->Offset = q->Offset.QuadPart; e->Arg[0] = s->Flags;
        __try { if (q->Length) e->Length = q->Length->LowPart; } __except (EXCEPTION_EXECUTE_HANDLER) { }
        break; }
    }
    i->Begin = KeQueryPerformanceCounter(NULL);
    IoCopyCurrentIrpStackLocationToNext(irp);
    IoSetCompletionRoutine(irp, done, i, TRUE, TRUE, TRUE);
    return IoCallDriver(x->Next, irp);
}

/* the calls without an IRP: FALSE means that the same will come with one, and is told of then */
/* (they come to the window's device too, which has none below it and no extension) */
#define NEXT DEVICE *x = dev->DeviceExtension; PDEVICE_OBJECT n = x ? x->Next : NULL; PFAST_IO_DISPATCH d = n ? n->DriverObject->FastIoDispatch : NULL; BOOLEAN ok
#define HAS(name) (d && d->SizeOfFastIoDispatch > FIELD_OFFSET(FAST_IO_DISPATCH, name) && d->name)
static void fast_told(DEVICE *x, USHORT op, PFILE_OBJECT f, PIO_STATUS_BLOCK io, ULONGLONG off, ULONG len, ULONG arg, LARGE_INTEGER begin)
{
    ITEM *i;
    if (!on(PM_FILE) || KeGetCurrentIrql() > APC_LEVEL || !(i = file_item(x, op, f))) return;
    i->Begin = begin; i->E.Status = io ? io->Status : 0; i->E.Done = io ? (ULONG)io->Information : 0; i->E.Offset = off; i->E.Length = len; i->E.Arg[0] = arg;
    send(i);
}
#define FAST(name, call, op, off, len, arg) { NEXT; LARGE_INTEGER b; if (!HAS(name)) return FALSE; b = KeQueryPerformanceCounter(NULL); ok = d->name call; if (ok) fast_told(x, op, f, io, off, len, arg, b); return ok; }

static BOOLEAN fast_check(PFILE_OBJECT f, PLARGE_INTEGER o, ULONG l, BOOLEAN w, ULONG k, BOOLEAN r, PIO_STATUS_BLOCK io, PDEVICE_OBJECT dev)
{ NEXT; if (!HAS(FastIoCheckIfPossible)) return FALSE; ok = d->FastIoCheckIfPossible(f, o, l, w, k, r, io, n); return ok; }
static BOOLEAN fast_read(PFILE_OBJECT f, PLARGE_INTEGER o, ULONG l, BOOLEAN w, ULONG k, PVOID b_, PIO_STATUS_BLOCK io, PDEVICE_OBJECT dev)
FAST(FastIoRead, (f, o, l, w, k, b_, io, n), PM_FAST_READ, o->QuadPart, l, 0)
static BOOLEAN fast_write(PFILE_OBJECT f, PLARGE_INTEGER o, ULONG l, BOOLEAN w, ULONG k, PVOID b_, PIO_STATUS_BLOCK io, PDEVICE_OBJECT dev)
FAST(FastIoWrite, (f, o, l, w, k, b_, io, n), PM_FAST_WRITE, o->QuadPart, l, 0)
static BOOLEAN fast_basic(PFILE_OBJECT f, BOOLEAN w, PFILE_BASIC_INFORMATION i, PIO_STATUS_BLOCK io, PDEVICE_OBJECT dev)
FAST(FastIoQueryBasicInfo, (f, w, i, io, n), PM_FAST_QUERY_BASIC, 0, 0, 0)
static BOOLEAN fast_standard(PFILE_OBJECT f, BOOLEAN w, PFILE_STANDARD_INFORMATION i, PIO_STATUS_BLOCK io, PDEVICE_OBJECT dev)
FAST(FastIoQueryStandardInfo, (f, w, i, io, n), PM_FAST_QUERY_STANDARD, 0, 0, 0)
static BOOLEAN fast_network(PFILE_OBJECT f, BOOLEAN w, PFILE_NETWORK_OPEN_INFORMATION i, PIO_STATUS_BLOCK io, PDEVICE_OBJECT dev)
FAST(FastIoQueryNetworkOpenInfo, (f, w, i, io, n), PM_FAST_QUERY_NETWORK, 0, 0, 0)
static BOOLEAN fast_lock(PFILE_OBJECT f, PLARGE_INTEGER o, PLARGE_INTEGER l, PEPROCESS p, ULONG k, BOOLEAN m, BOOLEAN e, PIO_STATUS_BLOCK io, PDEVICE_OBJECT dev)
FAST(FastIoLock, (f, o, l, p, k, m, e, io, n), PM_FAST_LOCK, o->QuadPart, l->LowPart, e)
static BOOLEAN fast_unlock(PFILE_OBJECT f, PLARGE_INTEGER o, PLARGE_INTEGER l, PEPROCESS p, ULONG k, PIO_STATUS_BLOCK io, PDEVICE_OBJECT dev)
FAST(FastIoUnlockSingle, (f, o, l, p, k, io, n), PM_FAST_UNLOCK, o->QuadPart, l->LowPart, 0)
static BOOLEAN fast_unlock_all(PFILE_OBJECT f, PEPROCESS p, PIO_STATUS_BLOCK io, PDEVICE_OBJECT dev)
FAST(FastIoUnlockAll, (f, p, io, n), PM_FAST_UNLOCK_ALL, 0, 0, 0)
static BOOLEAN fast_unlock_key(PFILE_OBJECT f, PVOID p, ULONG k, PIO_STATUS_BLOCK io, PDEVICE_OBJECT dev)
FAST(FastIoUnlockAllByKey, (f, p, k, io, n), PM_FAST_UNLOCK_ALL, 0, 0, k)
static BOOLEAN fast_control(PFILE_OBJECT f, BOOLEAN w, PVOID i, ULONG il, PVOID o, ULONG ol, ULONG c, PIO_STATUS_BLOCK io, PDEVICE_OBJECT dev)
FAST(FastIoDeviceControl, (f, w, i, il, o, ol, c, io, n), PM_FAST_CONTROL, 0, 0, c)
static BOOLEAN fast_mdl_read(PFILE_OBJECT f, PLARGE_INTEGER o, ULONG l, ULONG k, PMDL *m, PIO_STATUS_BLOCK io, PDEVICE_OBJECT dev)
FAST(MdlRead, (f, o, l, k, m, io, n), PM_FAST_MDL_READ, o->QuadPart, l, 0)
static BOOLEAN fast_mdl_read_done(PFILE_OBJECT f, PMDL m, PDEVICE_OBJECT dev)
{ NEXT; if (!HAS(MdlReadComplete)) return FALSE; ok = d->MdlReadComplete(f, m, n); return ok; }
static BOOLEAN fast_mdl_write(PFILE_OBJECT f, PLARGE_INTEGER o, ULONG l, ULONG k, PMDL *m, PIO_STATUS_BLOCK io, PDEVICE_OBJECT dev)
FAST(PrepareMdlWrite, (f, o, l, k, m, io, n), PM_FAST_MDL_WRITE, o->QuadPart, l, 0)
static BOOLEAN fast_mdl_write_done(PFILE_OBJECT f, PLARGE_INTEGER o, PMDL m, PDEVICE_OBJECT dev)
{ NEXT; if (!HAS(MdlWriteComplete)) return FALSE; ok = d->MdlWriteComplete(f, o, m, n); return ok; }
static BOOLEAN fast_read_packed(PFILE_OBJECT f, PLARGE_INTEGER o, ULONG l, ULONG k, PVOID b_, PMDL *m, PIO_STATUS_BLOCK io, struct _COMPRESSED_DATA_INFO *c, ULONG cl, PDEVICE_OBJECT dev)
FAST(FastIoReadCompressed, (f, o, l, k, b_, m, io, c, cl, n), PM_FAST_READ, o->QuadPart, l, 0)
static BOOLEAN fast_write_packed(PFILE_OBJECT f, PLARGE_INTEGER o, ULONG l, ULONG k, PVOID b_, PMDL *m, PIO_STATUS_BLOCK io, struct _COMPRESSED_DATA_INFO *c, ULONG cl, PDEVICE_OBJECT dev)
FAST(FastIoWriteCompressed, (f, o, l, k, b_, m, io, c, cl, n), PM_FAST_WRITE, o->QuadPart, l, 0)
static BOOLEAN fast_read_packed_done(PFILE_OBJECT f, PMDL m, PDEVICE_OBJECT dev)
{ NEXT; if (!HAS(MdlReadCompleteCompressed)) return FALSE; ok = d->MdlReadCompleteCompressed(f, m, n); return ok; }
static BOOLEAN fast_write_packed_done(PFILE_OBJECT f, PLARGE_INTEGER o, PMDL m, PDEVICE_OBJECT dev)
{ NEXT; if (!HAS(MdlWriteCompleteCompressed)) return FALSE; ok = d->MdlWriteCompleteCompressed(f, o, m, n); return ok; }
static BOOLEAN fast_query_open(PIRP irp, PFILE_NETWORK_OPEN_INFORMATION i, PDEVICE_OBJECT dev)
{
    PIO_STACK_LOCATION s = IoGetCurrentIrpStackLocation(irp); PFILE_OBJECT f = s->FileObject; PIO_STATUS_BLOCK io = &irp->IoStatus;
    NEXT; LARGE_INTEGER b;
    if (!HAS(FastIoQueryOpen)) return FALSE;
    b = KeQueryPerformanceCounter(NULL);
    s->DeviceObject = n; ok = d->FastIoQueryOpen(irp, i, n); s->DeviceObject = dev;
    if (ok) fast_told(x, PM_FAST_QUERY_OPEN, f, io, 0, 0, 0, b);
    return ok;
}
/* the file system's device goes away (a disk was taken out): so does the one over it */
static void fast_detach(PDEVICE_OBJECT dev, PDEVICE_OBJECT below)
{
    DEVICE *x = dev->DeviceExtension;
    IoDetachDevice(below); ObDereferenceObject(x->Base); IoDeleteDevice(dev);
}

static void watch_drive(WCHAR letter)
{
    WCHAR b[] = L"\\DosDevices\\X:\\"; UNICODE_STRING u; OBJECT_ATTRIBUTES a; IO_STATUS_BLOCK io; HANDLE h; PFILE_OBJECT f; PDEVICE_OBJECT top, base, dev, mine; DEVICE *x;
    b[12] = letter; RtlInitUnicodeString(&u, b); InitializeObjectAttributes(&a, &u, OBJ_CASE_INSENSITIVE, NULL, NULL);
    if (!NT_SUCCESS(ZwCreateFile(&h, SYNCHRONIZE | FILE_READ_ATTRIBUTES, &a, &io, NULL, 0, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, FILE_OPEN, FILE_DIRECTORY_FILE | FILE_SYNCHRONOUS_IO_NONALERT, NULL, 0))) return;
    if (NT_SUCCESS(ObReferenceObjectByHandle(h, 0, NULL, KernelMode, &f, NULL))) {
        top = IoGetRelatedDeviceObject(f); base = IoGetDeviceAttachmentBaseRef(top);
        for (mine = Driver->DeviceObject; mine; mine = mine->NextDevice) if (mine != Control && ((DEVICE *)mine->DeviceExtension)->Base == base) { ((DEVICE *)mine->DeviceExtension)->Letter = letter; break; }
        if (!mine && (top->DeviceType == FILE_DEVICE_DISK_FILE_SYSTEM || top->DeviceType == FILE_DEVICE_CD_ROM_FILE_SYSTEM) &&
            NT_SUCCESS(IoCreateDevice(Driver, sizeof(DEVICE), NULL, top->DeviceType, top->Characteristics & (FILE_REMOVABLE_MEDIA | FILE_READ_ONLY_DEVICE | FILE_DEVICE_SECURE_OPEN), FALSE, &dev))) {
            x = dev->DeviceExtension; x->Base = base; x->Letter = letter;
            dev->Flags |= top->Flags & (DO_BUFFERED_IO | DO_DIRECT_IO);
            if (NT_SUCCESS(IoAttachDeviceToDeviceStackSafe(dev, top, &x->Next))) { dev->Flags &= ~DO_DEVICE_INITIALIZING; base = NULL; }
            else IoDeleteDevice(dev);
        }
        if (base) ObDereferenceObject(base);
        ObDereferenceObject(f);
    }
    ZwClose(h);
}
static void watch_drives(ULONG mask) { int k; for (k = 0; k < 26; k++) if (mask >> k & 1) watch_drive((WCHAR)('A' + k)); }

/* ------------------------------------------------------------------------------------------------ processes */
static VOID told_process(HANDLE parent, HANDLE id, BOOLEAN create)
{
    ITEM *i; PEPROCESS p;
    if (!(Classes & PM_PROCESS) || id == Reader || !(i = new_item(create ? PM_PROC_START : PM_PROC_EXIT, 0))) return;
    if (create) { i->E.Arg[1] = i->E.Pid; }
    i->E.Arg[0] = (ULONG)(ULONG_PTR)parent; i->E.Pid = (ULONG)(ULONG_PTR)id;
    if (NT_SUCCESS(PsLookupProcessByProcessId(id, &p))) { RtlCopyMemory(i->E.Image, PsGetProcessImageFileName(p), 15); ObDereferenceObject(p); }
    send(i);
}
static VOID told_image(PUNICODE_STRING name, HANDLE id, PIMAGE_INFO info)
{
    ITEM *i;
    if (!(Classes & PM_PROCESS) || (id && id == Reader) || !(i = new_item(PM_PROC_IMAGE, PATH_MAX))) return;
    if (name && name->Buffer) add_path(&i->E, name->Buffer, name->Length);
    i->E.Pid = (ULONG)(ULONG_PTR)id; i->E.Offset = (ULONG_PTR)info->ImageBase; i->E.Length = (ULONG)info->ImageSize;
    if (!id) { RtlZeroMemory(i->E.Image, 16); RtlCopyMemory(i->E.Image, "System", 6); i->E.Pid = 4; }
    send(i);
}

/* ------------------------------------------------------------------------------------------------ the window's device */
static void stop(void)
{
    InterlockedExchange(&Classes, 0); unhook();
    drop_all();
}

static NTSTATUS control(PIRP irp)
{
    PIO_STACK_LOCATION s = IoGetCurrentIrpStackLocation(irp); NTSTATUS r = STATUS_SUCCESS; ULONG_PTR out = 0; PVOID b = irp->AssociatedIrp.SystemBuffer;
    ULONG in_ = s->Parameters.DeviceIoControl.InputBufferLength, room = s->Parameters.DeviceIoControl.OutputBufferLength; LUID l;
    switch (s->MajorFunction) {
    case IRP_MJ_CREATE:
        /* (only for those who may load drivers) */
        l.LowPart = SE_LOAD_DRIVER_PRIVILEGE; l.HighPart = 0;
        if (!SeSinglePrivilegeCheck(l, irp->RequestorMode)) r = STATUS_PRIVILEGE_NOT_HELD; else Reader = PsGetCurrentProcessId();
        break;
    case IRP_MJ_CLEANUP: stop(); break;
    case IRP_MJ_CLOSE: break;
    case IRP_MJ_DEVICE_CONTROL:
        switch (s->Parameters.DeviceIoControl.IoControlCode) {
        case PM_START: {
            PM_SETUP p; ULONG c;
            if (in_ < sizeof p || room < 4) { r = STATUS_BUFFER_TOO_SMALL; break; }
            p = *(PM_SETUP *)b; if (p.Version != PM_VERSION) { r = STATUS_REVISION_MISMATCH; break; }
            c = p.Classes & 7;
            if (c & PM_FILE) watch_drives(p.Drives);
            if ((c & PM_PROCESS) && !Notified) { PsSetCreateProcessNotifyRoutine(told_process, FALSE); PsSetLoadImageNotifyRoutine(told_image); Notified = TRUE; }
            if (c & PM_REGISTRY) { if (!hook()) c &= ~PM_REGISTRY; } else unhook();
            InterlockedExchange(&Classes, c); *(ULONG *)b = c; out = 4; break; }
        case PM_STOP: stop(); break;
        case PM_DRIVES: if (in_ < 4) r = STATUS_BUFFER_TOO_SMALL; else watch_drives(*(ULONG *)b); break;
        case PM_READ: if (room < 8192) r = STATUS_BUFFER_TOO_SMALL; else out = read_all(b, room); break;
        default: r = STATUS_INVALID_DEVICE_REQUEST;
        } break;
    default: r = STATUS_INVALID_DEVICE_REQUEST;
    }
    irp->IoStatus.Status = r; irp->IoStatus.Information = out; IoCompleteRequest(irp, IO_NO_INCREMENT);
    return r;
}

static NTSTATUS dispatch(PDEVICE_OBJECT dev, PIRP irp) { return dev == Control ? control(irp) : filter(dev, irp); }

NTSTATUS DriverEntry(PDRIVER_OBJECT drv, PUNICODE_STRING reg)
{
    UNICODE_STRING n, l; NTSTATUS s; int k;
    UNREFERENCED_PARAMETER(reg);
    Driver = drv; KeInitializeSpinLock(&Lock); KeInitializeSpinLock(&NameLock); InitializeListHead(&Items);
    for (k = 0; k <= IRP_MJ_MAXIMUM_FUNCTION; k++) drv->MajorFunction[k] = dispatch;
    Fast.SizeOfFastIoDispatch = sizeof Fast;
    Fast.FastIoCheckIfPossible = fast_check; Fast.FastIoRead = fast_read; Fast.FastIoWrite = fast_write; Fast.FastIoQueryBasicInfo = fast_basic;
    Fast.FastIoQueryStandardInfo = fast_standard; Fast.FastIoLock = fast_lock; Fast.FastIoUnlockSingle = fast_unlock; Fast.FastIoUnlockAll = fast_unlock_all;
    Fast.FastIoUnlockAllByKey = fast_unlock_key; Fast.FastIoDeviceControl = fast_control; Fast.FastIoDetachDevice = fast_detach; Fast.FastIoQueryNetworkOpenInfo = fast_network;
    Fast.MdlRead = fast_mdl_read; Fast.MdlReadComplete = fast_mdl_read_done; Fast.PrepareMdlWrite = fast_mdl_write; Fast.MdlWriteComplete = fast_mdl_write_done;
    Fast.FastIoReadCompressed = fast_read_packed; Fast.FastIoWriteCompressed = fast_write_packed; Fast.MdlReadCompleteCompressed = fast_read_packed_done;
    Fast.MdlWriteCompleteCompressed = fast_write_packed_done; Fast.FastIoQueryOpen = fast_query_open;
    drv->FastIoDispatch = &Fast;
    RtlInitUnicodeString(&n, PM_DEVICE); RtlInitUnicodeString(&l, PM_LINK);
    s = IoCreateDevice(drv, 0, &n, FILE_DEVICE_UNKNOWN, FILE_DEVICE_SECURE_OPEN, TRUE, &Control);
    if (!NT_SUCCESS(s)) return s;
    s = IoCreateSymbolicLink(&l, &n);
    if (!NT_SUCCESS(s)) { IoDeleteDevice(Control); return s; }
    Control->Flags &= ~DO_DEVICE_INITIALIZING;
    return STATUS_SUCCESS;                      /* (and no DriverUnload: see the top) */
}
