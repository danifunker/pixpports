/* window.c: PiXPMon, which shows the use of the registry, of files and of processes as it happens (the driver is driver.c)
   Part of pixpports, MIT licence. Names of operations and the way of the filter follow openprocmon, Copyright (c) 2019 progmboy, MIT licence. */
#define OEMRESOURCE
#include <windows.h>
#include <winioctl.h>
#include <commctrl.h>
#include <commdlg.h>
#include <shellapi.h>
#include <shlwapi.h>
#include <tlhelp32.h>
#include <dbt.h>
#include <stdio.h>
#include <stdlib.h>
#include "pixpmon.h"
#include "window.h"

#define APP L"PiXPMon"
#define KEY L"Software\\pixpports\\PiXPMon"
#define WM_EVENTS (WM_APP + 1)
#define MEMORY_MAX ((SIZE_T)192 << 20)          /* of events kept: then the capture stops */
enum { C_TIME, C_PROCESS, C_PID, C_OPERATION, C_PATH, C_RESULT, C_DETAIL, C_ALL };
static const WCHAR *const column[C_ALL] = { L"Time", L"Process", L"PID", L"Operation", L"Path", L"Result", L"Detail" };
enum { R_IS, R_IS_NOT, R_CONTAINS, R_CONTAINS_NOT, R_BEGINS, R_ENDS, R_LESS, R_MORE, R_ALL };
static const WCHAR *const relation[R_ALL] = { L"is", L"is not", L"contains", L"does not contain", L"begins with", L"ends with", L"less than", L"more than" };
enum { A_INCLUDE, A_EXCLUDE, A_MARK, A_ALL };
static const WCHAR *const action[A_ALL] = { L"Include", L"Exclude", L"Highlight" };
typedef struct { int Column, Relation, Action, On; WCHAR Value[260]; } RULE;
typedef struct { ULONG Pid; WCHAR Name[64], Path[MAX_PATH]; } PROCESS;
#define TEXT_MAX 2400

static HINSTANCE inst;
static HWND wnd, list, bar, status, finder;
static HANDLE dev = INVALID_HANDLE_VALUE;
static BOOL capture, follow = TRUE, top;
static ULONG classes = 7, lost;
static RULE *rule; static int rules;
static PM_EVENT **ev; static int evs, ev_room;
static int *shown; static int showns, shown_room;
static char **arena; static int arenas; static SIZE_T arena_used, arena_size, memory;
static PROCESS *proc; static int procs;
static WCHAR my_sid[200];
static struct { WCHAR Device[100]; WCHAR Letter; } volume[26]; static int volumes;
static FINDREPLACEW find; static WCHAR find_text[200];
static UINT find_msg;

static void say(const WCHAR *s, UINT icon) { MessageBoxW(wnd, s, APP, icon); }

/* ------------------------------------------------------------------------------------------------ what an event says */
static const WCHAR *result_name(LONG s, WCHAR *b)
{
    static const struct { ULONG s; const WCHAR *t; } n[] = {
        { 0, L"SUCCESS" }, { 0x103, L"PENDING" }, { 0x104, L"REPARSE" }, { 0x10B, L"NOTIFY CLEANUP" }, { 0x10C, L"NOTIFY ENUM DIR" }, { 0x80000005, L"BUFFER OVERFLOW" }, { 0x80000006, L"NO MORE FILES" },
        { 0x8000001A, L"NO MORE ENTRIES" }, { 0xC0000001, L"UNSUCCESSFUL" }, { 0xC0000003, L"INVALID INFO CLASS" }, { 0xC0000004, L"INFO LENGTH MISMATCH" }, { 0xC0000005, L"ACCESS VIOLATION" }, { 0xC0000008, L"INVALID HANDLE" }, { 0xC000000D, L"INVALID PARAMETER" }, { 0xC000000F, L"NO SUCH FILE" },
        { 0xC0000010, L"INVALID DEVICE REQUEST" }, { 0xC0000011, L"END OF FILE" }, { 0xC0000016, L"MORE PROCESSING" }, { 0xC0000022, L"ACCESS DENIED" }, { 0xC0000023, L"BUFFER TOO SMALL" },
        { 0xC0000024, L"OBJECT TYPE MISMATCH" }, { 0xC0000033, L"NAME INVALID" }, { 0xC0000034, L"NAME NOT FOUND" }, { 0xC0000035, L"NAME COLLISION" }, { 0xC0000039, L"PATH INVALID" }, { 0xC000003A, L"PATH NOT FOUND" },
        { 0xC000003B, L"PATH SYNTAX BAD" }, { 0xC0000043, L"SHARING VIOLATION" }, { 0xC0000054, L"FILE LOCK CONFLICT" }, { 0xC0000055, L"LOCK NOT GRANTED" }, { 0xC0000056, L"DELETE PENDING" }, { 0xC0000061, L"PRIVILEGE NOT HELD" }, { 0xC000007E, L"RANGE NOT LOCKED" }, { 0xC000007F, L"DISK FULL" }, { 0xC00000A2, L"WRITE PROTECTED" }, { 0xC00000A3, L"DEVICE NOT READY" },
        { 0xC00000BA, L"IS DIRECTORY" }, { 0xC00000BB, L"NOT SUPPORTED" }, { 0xC00000D4, L"NOT SAME DEVICE" }, { 0xC0000101, L"NOT EMPTY" }, { 0xC0000103, L"NOT A DIRECTORY" }, { 0xC0000120, L"CANCELLED" }, { 0xC0000121, L"CANNOT DELETE" }, { 0xC0000123, L"FILE DELETED" }, { 0xC0000128, L"FILE CLOSED" },
        { 0xC000017C, L"KEY DELETED" }, { 0xC000019F, L"LOG FILE FULL" }, { 0xC0000225, L"NOT FOUND" }, { 0xC0000275, L"NOT REPARSE POINT" } };
    int k; for (k = 0; k < sizeof n / sizeof *n; k++) if (n[k].s == (ULONG)s) return n[k].t;
    _snwprintf(b, 20, L"0x%08X", s); return b;
}

static const WCHAR *const info_name[] = { 0, L"Directory", L"FullDirectory", L"BothDirectory", L"Basic", L"Standard", L"Internal", L"Ea", L"Access", L"Name", L"Rename", L"Link", L"Names", L"Disposition", L"Position", L"FullEa", L"Mode", L"Alignment", L"All", L"Allocation", L"EndOfFile", L"AlternateName",
    L"Stream", L"Pipe", L"PipeLocal", L"PipeRemote", L"MailslotQuery", L"MailslotSet", L"Compression", L"ObjectId", L"Completion", L"MoveCluster", L"Quota", L"ReparsePoint", L"NetworkOpen", L"AttributeTag", L"Tracking", L"IdBothDirectory", L"IdFullDirectory", L"ValidDataLength", L"ShortName" };
static const WCHAR *const volume_name[] = { 0, L"Volume", L"Label", L"Size", L"Device", L"Attribute", L"Control", L"FullSize", L"ObjectId" };
#define NAMED(t, i) ((i) < sizeof t / sizeof *t && t[i] ? t[i] : L"?")

static void operation(const PM_EVENT *e, WCHAR *b, int n)
{
    static const WCHAR *const reg[] = { L"RegOpenKey", L"RegCreateKey", L"RegCloseKey", L"RegQueryValue", L"RegSetValue", L"RegDeleteValue", L"RegDeleteKey", L"RegEnumKey", L"RegEnumValue", L"RegQueryKey", L"RegFlushKey", L"RegLoadKey", L"RegUnloadKey" };
    static const WCHAR *const irp[] = { L"CreateFile", L"CreatePipe", L"CloseHandle", L"ReadFile", L"WriteFile", 0, 0, L"QueryEaFile", L"SetEaFile", L"FlushBuffersFile", 0, 0, L"QueryDirectory", L"FileSystemControl", L"DeviceIoControl", L"InternalDeviceIoControl", L"Shutdown", L"LockFile", L"CloseFile", L"CreateMailslot", L"QuerySecurityFile", L"SetSecurityFile", L"Power", L"SystemControl", L"DeviceChange", L"QueryInformationQuota", L"SetInformationQuota", L"PlugAndPlay" };
    static const WCHAR *const fast[] = { L"ReadFile", L"WriteFile", L"QueryBasicInformationFile", L"QueryStandardInformationFile", L"QueryNetworkOpenInformationFile", L"QueryOpen", L"LockFile", L"UnlockFile", L"UnlockAllFile", L"DeviceIoControl", L"ReadFile", L"WriteFile" };
    static const WCHAR *const pr[] = { L"Process Start", L"Process Exit", L"Load Image" };
    const WCHAR *s = L"?"; ULONG o = e->Op;
    if (o >= PM_PROC_START) s = NAMED(pr, o - PM_PROC_START);
    else if (o >= PM_FAST) s = NAMED(fast, o - PM_FAST);
    else if (o >= PM_IRP) {
        ULONG m = o - PM_IRP;
        if (m == 5 || m == 6) { _snwprintf(b, n, L"%s%sInformationFile", m == 5 ? L"Query" : L"Set", NAMED(info_name, e->Arg[0])); b[n - 1] = 0; return; }
        if (m == 10 || m == 11) { _snwprintf(b, n, L"%s%sInformationVolume", m == 10 ? L"Query" : L"Set", NAMED(volume_name, e->Arg[0])); b[n - 1] = 0; return; }
        s = m == 12 && e->Minor == 2 ? L"NotifyChangeDirectory" : m == 17 && e->Minor > 1 ? L"UnlockFile" : NAMED(irp, m);
    } else s = NAMED(reg, o - PM_REG_OPEN);
    lstrcpynW(b, s, n);
}

static BOOL starts(const WCHAR *s, const WCHAR *with, int *n) { *n = lstrlenW(with); return !_wcsnicmp(s, with, *n) && (!s[*n] || s[*n] == '\\'); }
static void path(const PM_EVENT *e, WCHAR *b, int n)
{
    WCHAR t[TEXT_MAX], u[260]; int k = e->PathBytes / 2, x, i;
    if (k > TEXT_MAX - 1) k = TEXT_MAX - 1;
    memcpy(t, e->Text, k * 2); t[k] = 0;
    for (i = 0; i < k; i++) if (t[i] < 32) t[i] = '?';
    if (e->Op < PM_IRP) {
        if (starts(t, L"\\REGISTRY\\MACHINE\\SOFTWARE\\Classes", &x)) _snwprintf(b, n, L"HKCR%s", t + x);
        else if (starts(t, L"\\REGISTRY\\MACHINE", &x)) _snwprintf(b, n, L"HKLM%s", t + x);
        else {
            _snwprintf(u, 260, L"\\REGISTRY\\USER\\%s_Classes", my_sid); u[259] = 0;
            if (*my_sid && starts(t, u, &x)) _snwprintf(b, n, L"HKCU\\Software\\Classes%s", t + x);
            else {
                _snwprintf(u, 260, L"\\REGISTRY\\USER\\%s", my_sid); u[259] = 0;
                if (*my_sid && starts(t, u, &x)) _snwprintf(b, n, L"HKCU%s", t + x);
                else if (starts(t, L"\\REGISTRY\\USER", &x)) _snwprintf(b, n, L"HKU%s", t + x);
                else lstrcpynW(b, t, n);
            }
        }
    } else {
        for (i = 0; i < volumes; i++) if (starts(t, volume[i].Device, &x)) { _snwprintf(b, n, L"%c:%s", volume[i].Letter, t + x); b[n - 1] = 0; return; }
        if (starts(t, L"\\SystemRoot", &x)) { GetWindowsDirectoryW(u, 260); _snwprintf(b, n, L"%s%s", u, t + x); }
        else if (!wcsncmp(t, L"\\??\\", 4)) lstrcpynW(b, t + 4, n);
        else if (*t == '\\' && e->Op >= PM_PROC_START) { GetWindowsDirectoryW(u, 260); _snwprintf(b, n, L"%.2s%s", u, t); }
        else lstrcpynW(b, t, n);
    }
    b[n - 1] = 0;
}

typedef struct { WCHAR *b; int n, at; } OUT_;
static void put(OUT_ *o, const WCHAR *f, ...)
{
    va_list a; int k;
    if (o->at >= o->n - 1) return;
    va_start(a, f); k = _vsnwprintf(o->b + o->at, o->n - o->at, f, a); va_end(a);
    o->at = k < 0 || o->at + k >= o->n ? o->n - 1 : o->at + k; o->b[o->at] = 0;
}
typedef struct { ULONG bit; const WCHAR *t; } BITS;
static void bits(OUT_ *o, ULONG v, const BITS *b, int n)
{
    int k, first = 1;
    for (k = 0; k < n; k++) if ((v & b[k].bit) == b[k].bit) { put(o, L"%s%s", first ? L"" : L", ", b[k].t); first = 0; v &= ~b[k].bit; }
    if (v) { put(o, L"%s0x%X", first ? L"" : L", ", v); first = 0; }
    if (first) put(o, L"None");
}
#define BITSOF(o, v, t) bits(o, v, t, sizeof t / sizeof *t)
static const BITS file_access[] = { { 0x1F01FF, L"All Access" }, { 0x120116, L"Generic Write" }, { 0x120089, L"Generic Read" }, { 0x1200A0, L"Generic Execute" }, { 1, L"Read Data/List Directory" }, { 2, L"Write Data/Add File" }, { 4, L"Append Data/Add Subdirectory" }, { 8, L"Read EA" }, { 0x10, L"Write EA" },
    { 0x20, L"Execute/Traverse" }, { 0x40, L"Delete Child" }, { 0x80, L"Read Attributes" }, { 0x100, L"Write Attributes" }, { 0x10000, L"Delete" }, { 0x20000, L"Read Control" }, { 0x40000, L"Write DAC" }, { 0x80000, L"Write Owner" }, { 0x100000, L"Synchronize" }, { 0x1000000, L"System Security" }, { 0x2000000, L"Maximum Allowed" } };
static const BITS key_access[] = { { 0xF003F, L"All Access" }, { 0x20019, L"Read" }, { 0x20006, L"Write" }, { 1, L"Query Value" }, { 2, L"Set Value" }, { 4, L"Create Sub Key" }, { 8, L"Enumerate Sub Keys" }, { 0x10, L"Notify" }, { 0x20, L"Create Link" }, { 0x10000, L"Delete" }, { 0x20000, L"Read Control" }, { 0x40000, L"Write DAC" },
    { 0x80000, L"Write Owner" }, { 0x1000000, L"System Security" }, { 0x2000000, L"Maximum Allowed" }, { 0x80000000, L"Generic Read" }, { 0x40000000, L"Generic Write" }, { 0x10000000, L"Generic All" } };
static const BITS options[] = { { 1, L"Directory" }, { 2, L"Write Through" }, { 4, L"Sequential Access" }, { 8, L"No Buffering" }, { 0x10, L"Synchronous IO Alert" }, { 0x20, L"Synchronous IO Non-Alert" }, { 0x40, L"Non-Directory File" }, { 0x80, L"Tree Connection" }, { 0x100, L"Complete If Oplocked" }, { 0x200, L"No EA Knowledge" },
    { 0x800, L"Random Access" }, { 0x1000, L"Delete On Close" }, { 0x2000, L"Open By ID" }, { 0x4000, L"Open For Backup" }, { 0x8000, L"No Compression" }, { 0x200000, L"Open Reparse Point" }, { 0x400000, L"Open No Recall" } };
static const BITS share[] = { { 1, L"Read" }, { 2, L"Write" }, { 4, L"Delete" } };
static const BITS attributes[] = { { 1, L"R" }, { 2, L"H" }, { 4, L"S" }, { 0x10, L"D" }, { 0x20, L"A" }, { 0x80, L"N" }, { 0x100, L"T" }, { 0x800, L"C" }, { 0x1000, L"O" } };

static void value(OUT_ *o, const PM_EVENT *e)
{
    static const WCHAR *const type[] = { L"REG_NONE", L"REG_SZ", L"REG_EXPAND_SZ", L"REG_BINARY", L"REG_DWORD", L"REG_DWORD_BIG_ENDIAN", L"REG_LINK", L"REG_MULTI_SZ", L"REG_RESOURCE_LIST", L"REG_FULL_RESOURCE_DESCRIPTOR", L"REG_RESOURCE_REQUIREMENTS_LIST", L"REG_QWORD" };
    const BYTE *d = (const BYTE *)e->Text + e->PathBytes; ULONG t = e->Arg[2], k;
    if (!e->Arg[3]) return;
    if (t < 12) put(o, L"Type: %s", type[t]); else put(o, L"Type: 0x%X", t);
    put(o, L", Length: %u", e->Length);
    if (!e->DataBytes) return;
    put(o, L", Data: ");
    if (t == REG_DWORD && e->DataBytes >= 4) put(o, L"%u (0x%X)", *(const UNALIGNED ULONG *)d, *(const UNALIGNED ULONG *)d);
    else if (t == REG_QWORD && e->DataBytes >= 8) put(o, L"%I64u", *(const UNALIGNED ULONGLONG *)d);
    else if (t == REG_SZ || t == REG_EXPAND_SZ || t == REG_MULTI_SZ || t == REG_LINK) {
        for (k = 0; k + 1 < e->DataBytes; k += 2) {
            WCHAR c = *(const UNALIGNED WCHAR *)(d + k);
            if (!c) { if (t != REG_MULTI_SZ || k + 4 >= e->DataBytes) break; put(o, L", "); } else put(o, L"%c", c < 32 ? ' ' : c);
        }
    } else for (k = 0; k < e->DataBytes && k < 64; k++) put(o, L"%02X ", d[k]);
}
static void data_name(OUT_ *o, const WCHAR *label, const PM_EVENT *e) { if (e->DataBytes) put(o, L"%s%.*s", label, e->DataBytes / 2, (const WCHAR *)((const char *)e->Text + e->PathBytes)); }

static void detail(const PM_EVENT *e, WCHAR *b, int n)
{
    static const WCHAR *const disposition[] = { L"Supersede", L"Open", L"Create", L"OpenIf", L"Overwrite", L"OverwriteIf" };
    static const WCHAR *const opened[] = { L"Superseded", L"Opened", L"Created", L"Overwritten", L"Exists", L"DoesNotExist" };
    static const WCHAR *const query[] = { L"Basic", L"Node", L"Full", L"Name", L"Cached", L"Flags" };
    OUT_ o; o.b = b; o.n = n; o.at = 0; *b = 0;
    switch (e->Op) {
    case PM_REG_OPEN: put(&o, L"Desired Access: "); BITSOF(&o, e->Arg[0], key_access); return;
    case PM_REG_CREATE: put(&o, L"Desired Access: "); BITSOF(&o, e->Arg[0], key_access); if (e->Arg[2]) put(&o, L", Disposition: %s", e->Arg[2] == 1 ? L"REG_CREATED_NEW_KEY" : L"REG_OPENED_EXISTING_KEY"); if (e->Arg[1] & 1) put(&o, L", Volatile"); return;
    case PM_REG_QUERY_VALUE: case PM_REG_SET_VALUE: value(&o, e); return;
    case PM_REG_ENUM_KEY: case PM_REG_ENUM_VALUE: put(&o, L"Index: %u", e->Arg[0]); data_name(&o, L", Name: ", e); return;
    case PM_REG_QUERY_KEY: put(&o, L"Query: %s", NAMED(query, e->Arg[1])); return;
    case PM_IRP + 0:
        put(&o, L"Desired Access: "); BITSOF(&o, e->Arg[0], file_access); put(&o, L", Disposition: %s, Options: ", NAMED(disposition, e->Arg[1] >> 24)); BITSOF(&o, e->Arg[1] & 0xFFFFFF, options);
        put(&o, L", Attributes: "); BITSOF(&o, e->Arg[3], attributes); put(&o, L", ShareMode: "); BITSOF(&o, e->Arg[2], share);
        if (e->Status >= 0 && e->Status != 0x104) put(&o, L", OpenResult: %s", NAMED(opened, e->Done)); return;
    case PM_IRP + 3: case PM_IRP + 4: case PM_FAST_READ: case PM_FAST_WRITE: case PM_FAST_MDL_READ: case PM_FAST_MDL_WRITE:
        if ((LONGLONG)e->Offset == -1) put(&o, L"Offset: end"); else if ((LONGLONG)e->Offset == -2 || e->Offset == 0xFFFFFFFFFFFFFFFEui64) put(&o, L"Offset: current"); else put(&o, L"Offset: %I64u", e->Offset);
        put(&o, L", Length: %u", e->Length); if (e->Status >= 0 && e->Done != e->Length) put(&o, L", Done: %u", e->Done);
        if (e->Op < PM_FAST && (e->Arg[0] & 1)) put(&o, L", Non-cached"); return;
    case PM_IRP + 6:
        switch (e->Arg[0]) {
        case 10: case 11: put(&o, L"ReplaceIfExists: %s", e->Arg[1] ? L"True" : L"False"); data_name(&o, L", FileName: ", e); return;
        case 13: put(&o, L"Delete: %s", e->Arg[1] ? L"True" : L"False"); return;
        case 14: put(&o, L"Position: %I64u", e->Offset); return;
        case 19: put(&o, L"AllocationSize: %I64u", e->Offset); return;
        case 20: put(&o, L"EndOfFile: %I64u", e->Offset); return;
        case 4: if (e->Arg[1]) { put(&o, L"Attributes: "); BITSOF(&o, e->Arg[1], attributes); } return;
        } return;
    case PM_IRP + 12: if (e->Minor == 1) data_name(&o, L"Filter: ", e); else put(&o, L"Filter: 0x%X", e->Arg[1]); return;
    case PM_IRP + 13: case PM_IRP + 14: case PM_FAST_CONTROL: put(&o, L"Control: 0x%08X (Device: 0x%X, Function: %u, Method: %u)", e->Arg[0], e->Arg[0] >> 16, e->Arg[0] >> 2 & 0xFFF, e->Arg[0] & 3); return;
    case PM_IRP + 17: case PM_FAST_LOCK: case PM_FAST_UNLOCK: if (e->Op != PM_IRP + 17 || e->Minor < 3) put(&o, L"Offset: %I64u, Length: %u", e->Offset, e->Length); return;
    case PM_PROC_START: put(&o, L"Parent PID: %u, Started by PID: %u", e->Arg[0], e->Arg[1]); return;
    case PM_PROC_EXIT: put(&o, L"Parent PID: %u", e->Arg[0]); return;
    case PM_PROC_IMAGE: put(&o, L"Image Base: 0x%I64X, Image Size: 0x%X", e->Offset, e->Length); return;
    }
}

static PROCESS *process(ULONG pid, const CHAR *image)
{
    int k; WCHAR w[20]; MultiByteToWideChar(CP_ACP, 0, image, -1, w, 20); w[15] = 0;
    for (k = procs - 1; k >= 0; k--) if (proc[k].Pid == pid && !_wcsnicmp(proc[k].Name, w, lstrlenW(w))) return &proc[k];
    return NULL;
}
static void add_process(ULONG pid, const WCHAR *name, const WCHAR *full)
{
    PROCESS *p;
    if (!(procs & 63)) proc = realloc(proc, (procs + 64) * sizeof *proc);
    p = &proc[procs++]; p->Pid = pid; lstrcpynW(p->Name, name, 64); lstrcpynW(p->Path, full, MAX_PATH);
}
static void text(const PM_EVENT *e, int c, WCHAR *b, int n)
{
    FILETIME f, l; SYSTEMTIME s; PROCESS *p; WCHAR t[24];
    *b = 0;
    switch (c) {
    case C_TIME: f.dwLowDateTime = (DWORD)e->Time; f.dwHighDateTime = (DWORD)(e->Time >> 32); FileTimeToLocalFileTime(&f, &l); FileTimeToSystemTime(&l, &s); _snwprintf(b, n, L"%02u:%02u:%02u.%07u", s.wHour, s.wMinute, s.wSecond, (ULONG)(e->Time % 10000000)); break;
    case C_PROCESS: if ((p = process(e->Pid, e->Image)) != NULL) lstrcpynW(b, p->Name, n); else MultiByteToWideChar(CP_ACP, 0, e->Image, -1, b, n); break;
    case C_PID: _snwprintf(b, n, L"%u", e->Pid); break;
    case C_OPERATION: operation(e, b, n); break;
    case C_PATH: path(e, b, n); if (!*b && e->Op >= PM_PROC_START) { p = process(e->Pid, e->Image); if (p) lstrcpynW(b, p->Path, n); } break;
    case C_RESULT: lstrcpynW(b, result_name(e->Status, t), n); break;
    case C_DETAIL: detail(e, b, n); break;
    }
}

/* ------------------------------------------------------------------------------------------------ filter */
static BOOL is_true(const RULE *r, const WCHAR *t)
{
    int a = lstrlenW(t), b = lstrlenW(r->Value);
    switch (r->Relation) {
    case R_IS: return !lstrcmpiW(t, r->Value);
    case R_IS_NOT: return lstrcmpiW(t, r->Value) != 0;
    case R_CONTAINS: return StrStrIW(t, r->Value) != NULL;
    case R_CONTAINS_NOT: return !StrStrIW(t, r->Value);
    case R_BEGINS: return a >= b && !_wcsnicmp(t, r->Value, b);
    case R_ENDS: return a >= b && !_wcsicmp(t + a - b, r->Value);
    case R_LESS: return r->Column == C_PID ? _wtoi(t) < _wtoi(r->Value) : lstrcmpiW(t, r->Value) < 0;
    case R_MORE: return r->Column == C_PID ? _wtoi(t) > _wtoi(r->Value) : lstrcmpiW(t, r->Value) > 0;
    }
    return FALSE;
}
/* one Exclude that is true hides; of the columns that have an Include, each needs one that is true */
static BOOL wanted(const PM_EVENT *e)
{
    WCHAR t[C_ALL][TEXT_MAX]; BOOL have[C_ALL] = { 0 }; int k, need = 0, met = 0;
    if (!(classes & PM_CLASS(e->Op))) return FALSE;
    for (k = 0; k < rules; k++) {
        const RULE *r = &rule[k]; BOOL y;
        if (!r->On || r->Action == A_MARK) continue;
        if (r->Action == A_INCLUDE && (met >> r->Column & 1)) continue;
        if (!have[r->Column]) { text(e, r->Column, t[r->Column], TEXT_MAX); have[r->Column] = TRUE; }
        y = is_true(r, t[r->Column]);
        if (r->Action == A_EXCLUDE) { if (y) return FALSE; } else { need |= 1 << r->Column; if (y) met |= 1 << r->Column; }
    }
    return (need & ~met) == 0;
}
static BOOL marked(const PM_EVENT *e)
{
    WCHAR t[TEXT_MAX]; int k;
    for (k = 0; k < rules; k++) if (rule[k].On && rule[k].Action == A_MARK) { text(e, rule[k].Column, t, TEXT_MAX); if (is_true(&rule[k], t)) return TRUE; }
    return FALSE;
}
static void add_rule(int c, int r, const WCHAR *v, int a)
{
    RULE *n;
    rule = realloc(rule, (rules + 1) * sizeof *rule); n = &rule[rules++];
    n->Column = c; n->Relation = r; n->Action = a; n->On = TRUE; lstrcpynW(n->Value, v, 260);
}
static void default_rules(void)
{
    rules = 0;
    add_rule(C_PROCESS, R_IS, L"System", A_EXCLUDE); add_rule(C_PATH, R_ENDS, L"pagefile.sys", A_EXCLUDE); add_rule(C_PATH, R_CONTAINS, L"\\$Mft", A_EXCLUDE); add_rule(C_PATH, R_ENDS, L"\\$LogFile", A_EXCLUDE);
    add_rule(C_PATH, R_ENDS, L"\\$Bitmap", A_EXCLUDE); add_rule(C_PATH, R_ENDS, L"\\$Directory", A_EXCLUDE);
}
static void keep_settings(void)
{
    HKEY k; WINDOWPLACEMENT p; DWORD n = top;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, KEY, 0, NULL, 0, KEY_ALL_ACCESS, NULL, &k, NULL)) return;
    RegSetValueExW(k, L"Rules", 0, REG_BINARY, (BYTE *)rule, rules * sizeof *rule); RegSetValueExW(k, L"Classes", 0, REG_DWORD, (BYTE *)&classes, 4); RegSetValueExW(k, L"OnTop", 0, REG_DWORD, (BYTE *)&n, 4);
    p.length = sizeof p; if (wnd && GetWindowPlacement(wnd, &p)) RegSetValueExW(k, L"Window", 0, REG_BINARY, (BYTE *)&p, sizeof p);
    RegCloseKey(k);
}
static void get_settings(WINDOWPLACEMENT *p)
{
    HKEY k; DWORD n, t;
    default_rules();
    if (RegOpenKeyExW(HKEY_CURRENT_USER, KEY, 0, KEY_READ, &k)) return;
    n = 0;
    if (!RegQueryValueExW(k, L"Rules", 0, &t, NULL, &n) && t == REG_BINARY && n % sizeof *rule == 0 && n < 1000000) {
        rule = realloc(rule, n + sizeof *rule); rules = n / sizeof *rule; RegQueryValueExW(k, L"Rules", 0, NULL, (BYTE *)rule, &n);
        for (t = 0; t < (DWORD)rules; t++) { rule[t].Value[259] = 0; if ((unsigned)rule[t].Column >= C_ALL || (unsigned)rule[t].Relation >= R_ALL || (unsigned)rule[t].Action >= A_ALL) rule[t].Column = rule[t].On = 0; }
    }
    n = 4; if (!RegQueryValueExW(k, L"Classes", 0, NULL, (BYTE *)&t, &n) && (t & 7)) classes = t & 7;
    n = 4; if (!RegQueryValueExW(k, L"OnTop", 0, NULL, (BYTE *)&t, &n)) top = t != 0;
    n = sizeof *p; if (RegQueryValueExW(k, L"Window", 0, NULL, (BYTE *)p, &n) || n != sizeof *p) p->length = 0;
    RegCloseKey(k);
}

/* ------------------------------------------------------------------------------------------------ the driver */
static BOOL privilege(const WCHAR *name)
{
    HANDLE t; TOKEN_PRIVILEGES p; BOOL ok;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_ADJUST_PRIVILEGES | TOKEN_QUERY, &t)) return FALSE;
    p.PrivilegeCount = 1; p.Privileges[0].Attributes = SE_PRIVILEGE_ENABLED;
    ok = LookupPrivilegeValueW(NULL, name, &p.Privileges[0].Luid) && AdjustTokenPrivileges(t, FALSE, &p, 0, NULL, NULL) && GetLastError() == ERROR_SUCCESS;
    CloseHandle(t);
    return ok;
}
static BOOL open_driver(WCHAR *why, int n)
{
    SC_HANDLE m, s; WCHAR p[MAX_PATH]; DWORD e;
    if (!privilege(L"SeLoadDriverPrivilege")) { lstrcpynW(why, L"PiXPMon must be started by an administrator: it loads a driver.", n); return FALSE; }
    dev = CreateFileW(PM_OPEN, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL);
    if (dev != INVALID_HANDLE_VALUE) return TRUE;
    if (GetLastError() == ERROR_ACCESS_DENIED || GetLastError() == ERROR_SHARING_VIOLATION) { lstrcpynW(why, L"PiXPMon is running already.", n); return FALSE; }
    GetModuleFileNameW(NULL, p, MAX_PATH); lstrcpynW(PathFindFileNameW(p), L"pixpmon.sys", 20);
    if (GetFileAttributesW(p) == INVALID_FILE_ATTRIBUTES) { lstrcpynW(why, L"pixpmon.sys is not in the folder of pixpmon.exe.", n); return FALSE; }
    m = OpenSCManagerW(NULL, NULL, SC_MANAGER_ALL_ACCESS); s = NULL;
    if (m) {
        s = CreateServiceW(m, L"PiXPMon", L"PiXPMon", SERVICE_ALL_ACCESS, SERVICE_KERNEL_DRIVER, SERVICE_DEMAND_START, SERVICE_ERROR_NORMAL, p, NULL, NULL, NULL, NULL, NULL);
        if (!s) { s = OpenServiceW(m, L"PiXPMon", SERVICE_ALL_ACCESS); if (s) ChangeServiceConfigW(s, SERVICE_NO_CHANGE, SERVICE_NO_CHANGE, SERVICE_NO_CHANGE, p, NULL, NULL, NULL, NULL, NULL, NULL); }
    }
    e = s && StartServiceW(s, 0, NULL) ? 0 : GetLastError();
    /* (nothing of it is left: the entry goes when Windows is started again, and the driver with it) */
    if (s) { DeleteService(s); CloseServiceHandle(s); }
    if (m) CloseServiceHandle(m);
    dev = CreateFileW(PM_OPEN, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL);
    if (dev != INVALID_HANDLE_VALUE) return TRUE;
    _snwprintf(why, n, L"The driver pixpmon.sys could not be started (error %u).", e ? e : GetLastError()); why[n - 1] = 0;
    return FALSE;
}
static ULONG drives(void)
{
    ULONG m = GetLogicalDrives(), r = 0; int k; WCHAR p[] = L"A:\\", d[3] = L"A:", t[100]; UINT old = SetErrorMode(SEM_FAILCRITICALERRORS);
    volumes = 0;
    for (k = 0; k < 26; k++) if (m >> k & 1) {
        UINT y; p[0] = d[0] = (WCHAR)('A' + k); y = GetDriveTypeW(p);
        if (y == DRIVE_FIXED || (k > 1 && (y == DRIVE_REMOVABLE || y == DRIVE_CDROM) && GetVolumeInformationW(p, NULL, 0, NULL, NULL, NULL, NULL, 0))) r |= 1u << k;
        if (y != DRIVE_REMOTE && QueryDosDeviceW(d, t, 100)) { lstrcpynW(volume[volumes].Device, t, 100); volume[volumes++].Letter = p[0]; }
    }
    SetErrorMode(old);
    return r;
}
static BOOL set_capture(BOOL on)
{
    DWORD n; PM_SETUP s; ULONG got = 0;
    if (!on) { DeviceIoControl(dev, PM_STOP, NULL, 0, NULL, 0, &n, NULL); capture = FALSE; return TRUE; }
    s.Version = PM_VERSION; s.Classes = classes; s.Drives = drives();
    if (!DeviceIoControl(dev, PM_START, &s, sizeof s, &got, 4, &n, NULL)) return FALSE;
    capture = TRUE;
    return got == classes;
}
static DWORD WINAPI reader(void *x)
{
    DWORD room = 1 << 20, n; PM_BATCH *b = VirtualAlloc(NULL, room, MEM_COMMIT, PAGE_READWRITE);
    for (;;) {
        if (DeviceIoControl(dev, PM_READ, NULL, 0, b, room, &n, NULL) && n >= sizeof *b && (b->Bytes || b->Lost)) {
            SendMessageW((HWND)x, WM_EVENTS, 0, (LPARAM)b);
            if (b->Bytes > room / 2) continue;
        }
        Sleep(100);
    }
}

static BOOL take(const PM_BATCH *b)
{
    const char *p = (const char *)(b + 1), *end = p + b->Bytes;
    lost += b->Lost;
    while (p + PM_HEAD <= end) {
        const PM_EVENT *e = (const PM_EVENT *)p; PM_EVENT *c;
        if (e->Size < PM_HEAD || p + e->Size > end) break;
        p += e->Size;
        if (memory > MEMORY_MAX) return FALSE;
        if (arena_used + e->Size > arena_size) {
            char *a = VirtualAlloc(NULL, 4 << 20, MEM_COMMIT, PAGE_READWRITE); if (!a) return FALSE;
            arena = realloc(arena, (arenas + 1) * sizeof *arena); arena[arenas++] = a; arena_used = 0; arena_size = 4 << 20; memory += arena_size;
        }
        c = (PM_EVENT *)(arena[arenas - 1] + arena_used); memcpy(c, e, e->Size); arena_used += e->Size;
        if (e->Op == PM_PROC_IMAGE) {
            WCHAR t[TEXT_MAX]; int l; path(c, t, TEXT_MAX); l = lstrlenW(t);
            if (l > 4 && !_wcsicmp(t + l - 4, L".exe") && !process(c->Pid, c->Image)) add_process(c->Pid, PathFindFileNameW(t), t);
        }
        if (evs == ev_room) { ev_room = ev_room ? ev_room * 2 : 4096; ev = realloc(ev, ev_room * sizeof *ev); }
        ev[evs++] = c;
        if (wanted(c)) { if (showns == shown_room) { shown_room = shown_room ? shown_room * 2 : 4096; shown = realloc(shown, shown_room * sizeof *shown); } shown[showns++] = evs - 1; }
    }
    return TRUE;
}
static void clear(void) { int k; for (k = 0; k < arenas; k++) VirtualFree(arena[k], 0, MEM_RELEASE); arenas = 0; arena_used = arena_size = memory = 0; evs = showns = 0; lost = 0; }

static BOOL save(const WCHAR *name)
{
    FILE *f = _wfopen(name, L"wb"); int k, c, i; static WCHAR t[TEXT_MAX]; static char u[TEXT_MAX * 4];
    if (!f) return FALSE;
    fputs("\xEF\xBB\xBF", f);
    for (c = 0; c < C_ALL; c++) fprintf(f, "%s\"%ls\"", c ? "," : "", column[c]);
    fputs("\r\n", f);
    for (k = 0; k < showns; k++) {
        for (c = 0; c < C_ALL; c++) {
            text(ev[shown[k]], c, t, TEXT_MAX); i = WideCharToMultiByte(CP_UTF8, 0, t, -1, u, sizeof u, NULL, NULL); u[i > 0 ? i - 1 : 0] = 0;
            if (c) fputc(',', f);
            fputc('"', f); for (i = 0; u[i]; i++) { if (u[i] == '"') fputc('"', f); fputc(u[i], f); } fputc('"', f);
        }
        fputs("\r\n", f);
    }
    c = ferror(f);
    return !fclose(f) && !c;
}

/* ------------------------------------------------------------------------------------------------ window */
static void show_state(void)
{
    WCHAR b[300]; MENUITEMINFOW i; HMENU m = GetMenu(wnd);
    (void)i;
    _snwprintf(b, 300, L"%d of %d events%s%s", showns, evs, evs && showns != evs ? L" (the others are filtered out)" : L"", capture ? L"" : L". The capture is off"); b[299] = 0;
    if (lost) _snwprintf(b + lstrlenW(b), 60, L". %u lost: too many at once", lost);
    SendMessageW(status, SB_SETTEXTW, 0, (LPARAM)b);
    CheckMenuItem(m, ID_CAPTURE, capture ? MF_CHECKED : 0); CheckMenuItem(m, ID_SCROLL, follow ? MF_CHECKED : 0); CheckMenuItem(m, ID_TOP, top ? MF_CHECKED : 0);
    CheckMenuItem(m, ID_REG, classes & 1 ? MF_CHECKED : 0); CheckMenuItem(m, ID_FILES, classes & 2 ? MF_CHECKED : 0); CheckMenuItem(m, ID_PROC, classes & 4 ? MF_CHECKED : 0);
    SendMessageW(bar, TB_CHECKBUTTON, ID_CAPTURE, capture); SendMessageW(bar, TB_CHECKBUTTON, ID_SCROLL, follow);
    SendMessageW(bar, TB_CHECKBUTTON, ID_REG, (classes & 1) != 0); SendMessageW(bar, TB_CHECKBUTTON, ID_FILES, (classes & 2) != 0); SendMessageW(bar, TB_CHECKBUTTON, ID_PROC, (classes & 4) != 0);
}
static void show_list(BOOL all)
{
    ListView_SetItemCountEx(list, showns, all ? 0 : LVSICF_NOINVALIDATEALL | LVSICF_NOSCROLL);
    if (follow && showns) ListView_EnsureVisible(list, showns - 1, FALSE);
    if (all) InvalidateRect(list, NULL, TRUE);
    show_state();
}
static int selected(void) { return ListView_GetNextItem(list, -1, LVNI_SELECTED); }
static void go(int k) { ListView_SetItemState(list, -1, 0, LVIS_SELECTED); ListView_SetItemState(list, k, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED); ListView_EnsureVisible(list, k, FALSE); }
static void refilter(void)
{
    int k, s = selected(), keep = s >= 0 ? shown[s] : -1, at = -1; HCURSOR c = SetCursor(LoadCursorW(NULL, (LPCWSTR)IDC_WAIT));
    if (shown_room < evs) { shown_room = evs + 4096; shown = realloc(shown, shown_room * sizeof *shown); }
    for (k = showns = 0; k < evs; k++) if (wanted(ev[k])) { if (k <= keep) at = showns; shown[showns++] = k; }
    show_list(TRUE); if (at >= 0) go(at);
    SetCursor(c);
}
static void find_next(BOOL down)
{
    int k = selected(), c; WCHAR t[TEXT_MAX];
    if (!*find_text) return;
    for (k = k < 0 ? (down ? 0 : showns - 1) : k + (down ? 1 : -1); k >= 0 && k < showns; k += down ? 1 : -1)
        for (c = C_PROCESS; c < C_ALL; c++) { text(ev[shown[k]], c, t, TEXT_MAX); if (find.Flags & FR_MATCHCASE ? wcsstr(t, find_text) != NULL : StrStrIW(t, find_text) != NULL) { follow = FALSE; go(k); show_state(); return; } }
    MessageBeep(MB_ICONASTERISK);
}
static void copy(void)
{
    int k = -1, c; SIZE_T n = 0, room = 65536; WCHAR *b = malloc(room * 2), t[TEXT_MAX]; HGLOBAL g;
    while ((k = ListView_GetNextItem(list, k, LVNI_SELECTED)) >= 0) for (c = 0; c < C_ALL; c++) {
        int l; text(ev[shown[k]], c, t, TEXT_MAX); l = lstrlenW(t);
        if (n + l + 4 > room) b = realloc(b, (room = room * 2 + l) * 2);
        memcpy(b + n, t, l * 2); n += l; if (c < C_ALL - 1) b[n++] = '\t'; else { b[n++] = '\r'; b[n++] = '\n'; }
    }
    if (n && (g = GlobalAlloc(GMEM_MOVEABLE, n * 2 + 2)) != NULL) {
        WCHAR *p = GlobalLock(g); memcpy(p, b, n * 2); p[n] = 0; GlobalUnlock(g);
        if (OpenClipboard(wnd)) { EmptyClipboard(); SetClipboardData(CF_UNICODETEXT, g); CloseClipboard(); } else GlobalFree(g);
    }
    free(b);
}
/* the key in the Registry Editor, or the file in Explorer */
static void jump(void)
{
    int k = selected(); WCHAR t[TEXT_MAX], a[TEXT_MAX + 40]; const PM_EVENT *e;
    if (k < 0) return;
    e = ev[shown[k]]; path(e, t, TEXT_MAX);
    if (e->Op < PM_IRP) {
        static const WCHAR *const sh[][2] = { { L"HKLM", L"HKEY_LOCAL_MACHINE" }, { L"HKCU", L"HKEY_CURRENT_USER" }, { L"HKCR", L"HKEY_CLASSES_ROOT" }, { L"HKU", L"HKEY_USERS" } }; int i, x; HKEY r;
        if (e->Op == PM_REG_QUERY_VALUE || e->Op == PM_REG_SET_VALUE || e->Op == PM_REG_DELETE_VALUE) { WCHAR *s = wcsrchr(t, '\\'); if (s) *s = 0; }
        for (i = 0; i < 4; i++) if (starts(t, sh[i][0], &x)) break;
        if (i == 4) return;
        _snwprintf(a, TEXT_MAX + 40, L"My Computer\\%s%s", sh[i][1], t + x); a[TEXT_MAX + 39] = 0;
        if (!RegCreateKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Applets\\Regedit", 0, NULL, 0, KEY_SET_VALUE, NULL, &r, NULL)) { RegSetValueExW(r, L"LastKey", 0, REG_SZ, (BYTE *)a, lstrlenW(a) * 2 + 2); RegCloseKey(r); }
        ShellExecuteW(wnd, NULL, L"regedit.exe", L"-m", NULL, SW_SHOWNORMAL);
    } else if (*t) {
        while (GetFileAttributesW(t) == INVALID_FILE_ATTRIBUTES && PathRemoveFileSpecW(t)) ;
        _snwprintf(a, TEXT_MAX + 40, L"/select,\"%s\"", t); a[TEXT_MAX + 39] = 0;
        ShellExecuteW(wnd, NULL, L"explorer.exe", a, NULL, SW_SHOWNORMAL);
    }
}

static void event_text(HWND d)
{
    int k = selected(); WCHAR t[TEXT_MAX], b[9000]; OUT_ o; const PM_EVENT *e; PROCESS *p; int c;
    o.b = b; o.n = 9000; o.at = 0; *b = 0;
    if (k >= 0) {
        e = ev[shown[k]]; p = process(e->Pid, e->Image);
        for (c = 0; c < C_ALL; c++) { text(e, c, t, TEXT_MAX); put(&o, L"%s:\t%s%s\r\n", column[c], lstrlenW(column[c]) < 8 ? L"\t" : L"", t); }
        put(&o, L"Thread:\t\t%u\r\nDuration:\t\t%u.%06u s\r\n", e->Tid, e->Duration / 1000000, e->Duration % 1000000);
        if (p && *p->Path) put(&o, L"Program:\t\t%s\r\n", p->Path);
    }
    SetDlgItemTextW(d, ID_TEXT, b);
}
static INT_PTR CALLBACK event_dialog(HWND d, UINT m, WPARAM w, LPARAM l)
{
    int k;
    (void)l;
    if (m == WM_INITDIALOG) { event_text(d); SetFocus(GetDlgItem(d, IDOK)); return FALSE; }
    if (m != WM_COMMAND) return FALSE;
    switch (LOWORD(w)) {
    case ID_PREV: case ID_NEXT: k = selected() + (LOWORD(w) == ID_NEXT ? 1 : -1); if (k >= 0 && k < showns) { go(k); event_text(d); } return TRUE;
    case IDOK: case IDCANCEL: EndDialog(d, 0); return TRUE;
    }
    return FALSE;
}

static void show_rules(HWND v, const RULE *r, int n)
{
    int k; LVITEMW i;
    ListView_DeleteAllItems(v);
    for (k = 0; k < n; k++) {
        ZeroMemory(&i, sizeof i); i.mask = LVIF_TEXT | LVIF_PARAM; i.iItem = k; i.pszText = (WCHAR *)column[r[k].Column]; i.lParam = k; ListView_InsertItem(v, &i);
        ListView_SetItemText(v, k, 1, (WCHAR *)relation[r[k].Relation]); ListView_SetItemText(v, k, 2, (WCHAR *)r[k].Value); ListView_SetItemText(v, k, 3, (WCHAR *)action[r[k].Action]);
        ListView_SetCheckState(v, k, r[k].On);
    }
}
static INT_PTR CALLBACK filter_dialog(HWND d, UINT m, WPARAM w, LPARAM l)
{
    static RULE *r; static int n; HWND v = GetDlgItem(d, ID_RULES); int k;
    (void)l;
    switch (m) {
    case WM_INITDIALOG: {
        static const struct { const WCHAR *t; int w; } c[] = { { L"Column", 85 }, { L"Relation", 95 }, { L"Value", 260 }, { L"Action", 70 } }; LVCOLUMNW q;
        r = malloc((rules + 1) * sizeof *r); memcpy(r, rule, rules * sizeof *r); n = rules;
        ListView_SetExtendedListViewStyle(v, LVS_EX_CHECKBOXES | LVS_EX_FULLROWSELECT);
        for (k = 0; k < 4; k++) { q.mask = LVCF_TEXT | LVCF_WIDTH; q.pszText = (WCHAR *)c[k].t; q.cx = c[k].w; ListView_InsertColumn(v, k, &q); }
        for (k = C_PROCESS; k < C_ALL; k++) SendDlgItemMessageW(d, ID_COLUMN, CB_ADDSTRING, 0, (LPARAM)column[k]);
        for (k = 0; k < R_ALL; k++) SendDlgItemMessageW(d, ID_RELATION, CB_ADDSTRING, 0, (LPARAM)relation[k]);
        for (k = 0; k < A_ALL; k++) SendDlgItemMessageW(d, ID_ACTION, CB_ADDSTRING, 0, (LPARAM)action[k]);
        SendDlgItemMessageW(d, ID_COLUMN, CB_SETCURSEL, 0, 0); SendDlgItemMessageW(d, ID_RELATION, CB_SETCURSEL, 0, 0); SendDlgItemMessageW(d, ID_ACTION, CB_SETCURSEL, 0, 0); SendDlgItemMessageW(d, ID_VALUE, EM_LIMITTEXT, 259, 0);
        show_rules(v, r, n); SetFocus(GetDlgItem(d, ID_VALUE)); return FALSE; }
    case WM_COMMAND:
        if (!r) return FALSE;     /* (the edit field still speaks while the window closes) */
        for (k = 0; k < n && k < ListView_GetItemCount(v); k++) r[k].On = ListView_GetCheckState(v, k);
        switch (LOWORD(w)) {
        case IDOK: case ID_ADD:
            if (GetWindowTextLengthW(GetDlgItem(d, ID_VALUE))) {
                r = realloc(r, (n + 1) * sizeof *r);
                r[n].Column = C_PROCESS + (int)SendDlgItemMessageW(d, ID_COLUMN, CB_GETCURSEL, 0, 0); r[n].Relation = (int)SendDlgItemMessageW(d, ID_RELATION, CB_GETCURSEL, 0, 0);
                r[n].Action = (int)SendDlgItemMessageW(d, ID_ACTION, CB_GETCURSEL, 0, 0); r[n].On = TRUE; GetDlgItemTextW(d, ID_VALUE, r[n].Value, 260); n++;
                SetDlgItemTextW(d, ID_VALUE, L""); show_rules(v, r, n);
            }
            if (LOWORD(w) == ID_ADD) return TRUE;
            free(rule); rule = r; rules = n; r = NULL; EndDialog(d, 1); return TRUE;
        case ID_REMOVE: k = ListView_GetNextItem(v, -1, LVNI_SELECTED); if (k >= 0) { memmove(r + k, r + k + 1, (n - k - 1) * sizeof *r); n--; show_rules(v, r, n); } return TRUE;
        case IDCANCEL: free(r); r = NULL; EndDialog(d, 0); return TRUE;
        }
    }
    return FALSE;
}

static void command(int id)
{
    WCHAR t[TEXT_MAX], n[MAX_PATH];
    if (id >= ID_ONLY && id < ID_MARK + C_ALL) {
        int k = selected(), c = id >= ID_MARK ? id - ID_MARK : id >= ID_WITHOUT ? id - ID_WITHOUT : id - ID_ONLY;
        if (k >= 0 && c < C_ALL) { text(ev[shown[k]], c, t, 260); add_rule(c, R_IS, t, id >= ID_MARK ? A_MARK : id >= ID_WITHOUT ? A_EXCLUDE : A_INCLUDE); refilter(); }
        return;
    }
    switch (id) {
    case ID_SAVE: {
        OPENFILENAMEW o; ZeroMemory(&o, sizeof o); lstrcpyW(n, L"pixpmon.csv"); o.lStructSize = sizeof o; o.hwndOwner = wnd; o.lpstrFilter = L"Comma separated (*.csv)\0*.csv\0"; o.lpstrFile = n; o.nMaxFile = MAX_PATH; o.lpstrDefExt = L"csv"; o.Flags = OFN_OVERWRITEPROMPT | OFN_HIDEREADONLY;
        if (GetSaveFileNameW(&o) && !save(n)) say(L"The file could not be written.", MB_ICONERROR); break; }
    case ID_EXIT: DestroyWindow(wnd); break;
    case ID_COPY: copy(); break;
    case ID_FIND: if (finder) { SetFocus(finder); break; } find.lStructSize = sizeof find; find.hwndOwner = wnd; find.lpstrFindWhat = find_text; find.wFindWhatLen = 200; find.Flags = (find.Flags & FR_MATCHCASE) | FR_DOWN | FR_HIDEWHOLEWORD; finder = FindTextW(&find); break;
    case ID_FINDNEXT: if (*find_text) find_next(TRUE); else command(ID_FIND); break;
    case ID_FINDPREV: if (*find_text) find_next(FALSE); else command(ID_FIND); break;
    case ID_CLEAR: clear(); show_list(TRUE); break;
    case ID_CAPTURE: if (!set_capture(!capture)) say(L"Not all could be watched.", MB_ICONWARNING); show_state(); break;
    case ID_SCROLL: follow = !follow; show_list(FALSE); break;
    case ID_EVENT: if (selected() >= 0) DialogBoxParamW(inst, (LPCWSTR)IDD_EVENT, wnd, event_dialog, 0); break;
    case ID_JUMP: jump(); break;
    case ID_TOP: top = !top; SetWindowPos(wnd, top ? HWND_TOPMOST : HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE); show_state(); break;
    case ID_REG: case ID_FILES: case ID_PROC: classes ^= 1 << (id - ID_REG); if (capture) { if (classes) set_capture(TRUE); else set_capture(FALSE); } refilter(); break;
    case ID_FILTER: if (DialogBoxParamW(inst, (LPCWSTR)IDD_FILTER, wnd, filter_dialog, 0)) refilter(); break;
    case ID_RESET: default_rules(); refilter(); break;
    case ID_ABOUT: say(L"PiXPMon 1.0\n\nWatches the registry, files and processes of Windows XP.\n\nPart of pixpports, MIT licence. After openprocmon, Copyright (c) 2019 progmboy, MIT licence.", MB_ICONINFORMATION); break;
    }
}

static void context(int x, int y)
{
    int k = selected(), c; HMENU m, a[3]; WCHAR t[TEXT_MAX], b[120]; static const WCHAR *const h[3] = { L"&Include only", L"E&xclude", L"&Highlight" };
    if (k < 0) return;
    m = CreatePopupMenu(); AppendMenuW(m, 0, ID_EVENT, L"&Properties...\tEnter"); AppendMenuW(m, 0, ID_JUMP, L"&Jump to\tCtrl+J"); AppendMenuW(m, 0, ID_COPY, L"&Copy\tCtrl+C"); AppendMenuW(m, MF_SEPARATOR, 0, NULL);
    for (k = 0; k < 3; k++) { a[k] = CreatePopupMenu(); AppendMenuW(m, MF_POPUP, (UINT_PTR)a[k], h[k]); }
    for (c = C_PROCESS; c < C_DETAIL; c++) {
        WCHAR *q; int i = 0; text(ev[shown[selected()]], c, t, TEXT_MAX); if (lstrlenW(t) > 60) lstrcpyW(t + 57, L"...");
        i = _snwprintf(b, 100, L"%s: ", column[c]); for (q = t; *q && i < 116; q++) { if (*q == '&') b[i++] = '&'; b[i++] = *q; } b[i] = 0;
        AppendMenuW(a[0], 0, ID_ONLY + c, b); AppendMenuW(a[1], 0, ID_WITHOUT + c, b); AppendMenuW(a[2], 0, ID_MARK + c, b);
    }
    TrackPopupMenu(m, TPM_RIGHTBUTTON, x, y, 0, wnd, NULL); DestroyMenu(m);
}

static void make_children(void)
{
    static const int width[C_ALL] = { 110, 110, 45, 130, 330, 110, 300 };
    static const struct { int i, id, style; const WCHAR *t; } b[] = { { STD_FILESAVE, ID_SAVE, 0, L"Save" }, { 0, 0, BTNS_SEP }, { STD_REDOW, ID_CAPTURE, BTNS_CHECK, L"Capture" }, { I_IMAGENONE, ID_SCROLL, BTNS_CHECK, L"Follow" }, { STD_DELETE, ID_CLEAR, 0, L"Clear" }, { 0, 0, BTNS_SEP }, { STD_PROPERTIES, ID_FILTER, 0, L"Filter" }, { STD_FIND, ID_FIND, 0, L"Find" }, { 0, 0, BTNS_SEP },
        { I_IMAGENONE, ID_REG, BTNS_CHECK, L"Registry" }, { I_IMAGENONE, ID_FILES, BTNS_CHECK, L"Files" }, { I_IMAGENONE, ID_PROC, BTNS_CHECK, L"Processes" } };
    TBBUTTON t; LVCOLUMNW c; int k;
    bar = CreateWindowExW(0, TOOLBARCLASSNAMEW, NULL, WS_CHILD | WS_VISIBLE | TBSTYLE_FLAT | TBSTYLE_LIST, 0, 0, 0, 0, wnd, NULL, inst, NULL);
    SendMessageW(bar, TB_BUTTONSTRUCTSIZE, sizeof t, 0); SendMessageW(bar, TB_LOADIMAGES, IDB_STD_SMALL_COLOR, (LPARAM)HINST_COMMCTRL);
    for (k = 0; k < sizeof b / sizeof *b; k++) { ZeroMemory(&t, sizeof t); t.iBitmap = b[k].i; t.idCommand = b[k].id; t.fsState = TBSTATE_ENABLED; t.fsStyle = (BYTE)(b[k].style | (b[k].id ? BTNS_AUTOSIZE : 0)); t.iString = (INT_PTR)b[k].t; SendMessageW(bar, TB_ADDBUTTONSW, 1, (LPARAM)&t); }
    status = CreateWindowExW(0, STATUSCLASSNAMEW, NULL, WS_CHILD | WS_VISIBLE | SBARS_SIZEGRIP, 0, 0, 0, 0, wnd, NULL, inst, NULL);
    list = CreateWindowExW(WS_EX_CLIENTEDGE, WC_LISTVIEWW, NULL, WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_OWNERDATA | LVS_SHOWSELALWAYS, 0, 0, 0, 0, wnd, NULL, inst, NULL);
    ListView_SetExtendedListViewStyle(list, LVS_EX_FULLROWSELECT | LVS_EX_HEADERDRAGDROP | LVS_EX_DOUBLEBUFFER);
    for (k = 0; k < C_ALL; k++) { c.mask = LVCF_TEXT | LVCF_WIDTH; c.pszText = (WCHAR *)column[k]; c.cx = width[k]; ListView_InsertColumn(list, k, &c); }
}

static LRESULT CALLBACK window(HWND h, UINT m, WPARAM w, LPARAM l)
{
    if (m == find_msg && find_msg) {
        FINDREPLACEW *f = (FINDREPLACEW *)l;
        if (f->Flags & FR_DIALOGTERM) finder = NULL; else if (f->Flags & FR_FINDNEXT) find_next((f->Flags & FR_DOWN) != 0);
        return 0;
    }
    switch (m) {
    case WM_CREATE: wnd = h; make_children(); return 0;
    case WM_SIZE: {
        RECT a, b; SendMessageW(bar, TB_AUTOSIZE, 0, 0); SendMessageW(status, WM_SIZE, 0, 0); GetWindowRect(bar, &a); GetWindowRect(status, &b);
        MoveWindow(list, 0, a.bottom - a.top, LOWORD(l), max(0, HIWORD(l) - (a.bottom - a.top) - (b.bottom - b.top)), TRUE); return 0; }
    case WM_SETFOCUS: SetFocus(list); return 0;
    case WM_EVENTS: { int was = showns; if (!take((PM_BATCH *)l) && capture) { set_capture(FALSE); show_list(FALSE); say(L"The memory for events is full: the capture is off now.\nClear the list (Ctrl+X) before it goes on.", MB_ICONWARNING); } else if (showns != was) show_list(FALSE); else show_state(); return 0; }
    case WM_COMMAND: command(LOWORD(w)); return 0;
    case WM_DEVICECHANGE: if (w == DBT_DEVICEARRIVAL && capture && (classes & PM_FILE)) { ULONG d = drives(); DWORD n; DeviceIoControl(dev, PM_DRIVES, &d, 4, NULL, 0, &n, NULL); } return TRUE;
    case WM_NOTIFY: {
        NMHDR *n = (NMHDR *)l;
        if (n->hwndFrom != list) break;
        if (n->code == LVN_GETDISPINFOW) { NMLVDISPINFOW *i = (NMLVDISPINFOW *)l; if ((i->item.mask & LVIF_TEXT) && i->item.iItem < showns) { static WCHAR t[TEXT_MAX]; text(ev[shown[i->item.iItem]], i->item.iSubItem, t, TEXT_MAX); lstrcpynW(i->item.pszText, t, i->item.cchTextMax); } return 0; }
        if (n->code == NM_DBLCLK || n->code == NM_RETURN) { command(ID_EVENT); return 0; }
        if (n->code == NM_RCLICK) { POINT p; GetCursorPos(&p); context(p.x, p.y); return 0; }
        if (n->code == NM_CUSTOMDRAW) { NMLVCUSTOMDRAW *d = (NMLVCUSTOMDRAW *)l; if (d->nmcd.dwDrawStage == CDDS_PREPAINT) return CDRF_NOTIFYITEMDRAW; if (d->nmcd.dwDrawStage == CDDS_ITEMPREPAINT && (int)d->nmcd.dwItemSpec < showns && marked(ev[shown[d->nmcd.dwItemSpec]])) d->clrTextBk = RGB(170, 235, 255); return CDRF_DODEFAULT; }
        break; }
    case WM_DESTROY: keep_settings(); set_capture(FALSE); PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(h, m, w, l);
}

static void get_names(void)
{
    HANDLE s = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0), t; PROCESSENTRY32W e; DWORD n; BYTE b[300]; e.dwSize = sizeof e;
    if (s != INVALID_HANDLE_VALUE) {
        if (Process32FirstW(s, &e)) do {
            MODULEENTRY32W m; HANDLE q = e.th32ProcessID > 4 ? CreateToolhelp32Snapshot(TH32CS_SNAPMODULE, e.th32ProcessID) : INVALID_HANDLE_VALUE; m.dwSize = sizeof m; m.szExePath[0] = 0;
            if (q != INVALID_HANDLE_VALUE) { if (!Module32FirstW(q, &m)) m.szExePath[0] = 0; CloseHandle(q); }
            add_process(e.th32ProcessID, e.szExeFile, m.szExePath);
        } while (Process32NextW(s, &e));
        CloseHandle(s);
    }
    if (OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &t)) {
        if (GetTokenInformation(t, TokenUser, b, sizeof b, &n)) {
            PSID i = ((TOKEN_USER *)b)->User.Sid; SID_IDENTIFIER_AUTHORITY *a = GetSidIdentifierAuthority(i); UCHAR k;
            _snwprintf(my_sid, 200, L"S-1-%u", a->Value[5]); for (k = 0; k < *GetSidSubAuthorityCount(i); k++) _snwprintf(my_sid + lstrlenW(my_sid), 12, L"-%u", *GetSidSubAuthority(i, k));
        }
        CloseHandle(t);
    }
}

/* pixpmon.exe [/save FILE.csv /seconds N [/all]]: with these, without a window: watches for N seconds and writes what it saw (/all: without the filter) */
int WINAPI wWinMain(HINSTANCE i, HINSTANCE p, WCHAR *cmd, int show)
{
    WNDCLASSW c; MSG m; HACCEL a; WINDOWPLACEMENT w; INITCOMMONCONTROLSEX x; WCHAR why[300], **v; int n, k, seconds = 0; const WCHAR *file = NULL; DWORD id; BOOL all = FALSE;
    (void)p; (void)cmd; inst = i; w.length = 0;
    v = CommandLineToArgvW(GetCommandLineW(), &n);
    for (k = 1; k < n; k++) if (!lstrcmpiW(v[k], L"/save") && k + 1 < n) file = v[++k]; else if (!lstrcmpiW(v[k], L"/seconds") && k + 1 < n) seconds = _wtoi(v[++k]); else if (!lstrcmpiW(v[k], L"/all")) all = TRUE;
    x.dwSize = sizeof x; x.dwICC = ICC_LISTVIEW_CLASSES | ICC_BAR_CLASSES; InitCommonControlsEx(&x);
    get_settings(&w); privilege(L"SeDebugPrivilege"); get_names();
    if (!open_driver(why, 300)) { if (file) return 2; say(why, MB_ICONERROR); return 1; }
    if (file) {
        PM_BATCH *b = VirtualAlloc(NULL, 1 << 20, MEM_COMMIT, PAGE_READWRITE); DWORD end = GetTickCount() + seconds * 1000, got;
        if (all) { rules = 0; classes = 7; }
        if (!set_capture(TRUE)) return 3;
        while ((LONG)(end - GetTickCount()) > 0) { Sleep(50); while (DeviceIoControl(dev, PM_READ, NULL, 0, b, 1 << 20, &got, NULL) && b->Bytes) if (!take(b)) break; }
        set_capture(FALSE);
        return save(file) ? 0 : 4;
    }
    find_msg = RegisterWindowMessageW(FINDMSGSTRINGW);
    ZeroMemory(&c, sizeof c); c.lpfnWndProc = window; c.hInstance = i; c.hIcon = LoadIconW(i, (LPCWSTR)IDI_APP); c.hCursor = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW); c.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1); c.lpszMenuName = (LPCWSTR)IDR_MENU; c.lpszClassName = L"PiXPMonWindow";
    RegisterClassW(&c);
    CreateWindowExW(0, c.lpszClassName, L"PiXPMon - registry, files and processes", WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, CW_USEDEFAULT, CW_USEDEFAULT, 780, 500, NULL, NULL, i, NULL);
    if (w.length) { if (w.showCmd == SW_SHOWMINIMIZED) w.showCmd = SW_SHOWNORMAL; SetWindowPlacement(wnd, &w); } else ShowWindow(wnd, show);
    if (top) SetWindowPos(wnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
    UpdateWindow(wnd);
    if (!set_capture(TRUE)) say(capture ? L"Not all could be watched: the registry of this Windows is not as PiXPMon knows it." : L"The driver did not start the capture.", MB_ICONWARNING);
    show_state(); CloseHandle(CreateThread(NULL, 0, reader, wnd, 0, &id));
    a = LoadAcceleratorsW(i, (LPCWSTR)IDR_ACCEL);
    while (GetMessageW(&m, NULL, 0, 0) > 0) if (!(finder && IsDialogMessageW(finder, &m)) && !TranslateAcceleratorW(wnd, a, &m)) { TranslateMessage(&m); DispatchMessageW(&m); }
    return 0;
}
