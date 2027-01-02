/* compat.c: what Process Hacker asks for and the ports of PiXPSP1 have not */
#include <ph.h>
#include <symprv.h>
#include <winsock2.h>
#include <iphlpapi.h>

void PixpCpuBrandString(char *text, unsigned size)
{
    HKEY key; DWORD n = size;
    memset(text, 0, size);
    if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, "HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0", 0, KEY_READ, &key) != ERROR_SUCCESS) return;
    if (RegQueryValueExA(key, "ProcessorNameString", NULL, NULL, (BYTE *)text, &n) != ERROR_SUCCESS) {
        n = size; memset(text, 0, size); RegQueryValueExA(key, "Identifier", NULL, NULL, (BYTE *)text, &n);
    }
    text[size - 1] = 0; RegCloseKey(key);
}

/* A walk along the chain of frames (x29, r11), which the compiler keeps for both processors. Where the thread is in a system call, whose
   routine has no frame, its caller is in the link register. */
NTSTATUS PixpWalkThreadStack(HANDLE ThreadHandle, HANDLE ProcessHandle, PPH_WALK_THREAD_STACK_CALLBACK Callback, PVOID Context)
{
    CONTEXT c; NTSTATUS status; PH_THREAD_STACK_FRAME f; ULONG_PTR pc, sp, fp, lr, pair[2]; int n;
    memset(&c, 0, sizeof c); c.ContextFlags = CONTEXT_ALL;
    if (!NT_SUCCESS(status = NtGetContextThread(ThreadHandle, &c))) return status;
    pc = c.Pc; sp = c.Sp; lr = c.Lr;
#ifdef _M_ARM64
    fp = c.Fp;
    { ULONG op = 0; if (!ReadProcessMemory(ProcessHandle, (PVOID)(pc - 4), &op, 4, NULL) || (op & 0xffe0001f) != 0xd4000001) lr = 0; }
#else
    pc &= ~1; lr &= ~1; fp = c.R11;
    { USHORT op = 0; if (!ReadProcessMemory(ProcessHandle, (PVOID)(pc - 2), &op, 2, NULL) || (op & 0xff00) != 0xdf00) lr = 0; }
#endif
    for (n = 0; n < 256; ++n) {
        ULONG_PTR next = 0, nfp = fp;
        if (lr) next = lr;
        else if (fp >= sp && !(fp & (sizeof(PVOID) - 1)) && ReadProcessMemory(ProcessHandle, (PVOID)fp, pair, sizeof pair, NULL)) {
            nfp = pair[0]; next = pair[1];
#ifdef _M_ARM
            next &= ~1;
#endif
        }
        memset(&f, 0, sizeof f);
        f.PcAddress = (PVOID)pc; f.ReturnAddress = (PVOID)next; f.FrameAddress = (PVOID)fp; f.StackAddress = (PVOID)sp;
#ifdef _WIN64
        f.Flags = PH_THREAD_STACK_FRAME_AMD64;
#else
        f.Flags = PH_THREAD_STACK_FRAME_I386 | PH_THREAD_STACK_FRAME_FPO_DATA_PRESENT; /* (or the window says "No unwind info") */
#endif
        if (!Callback(&f, Context) || !next) break;
        if (lr) lr = 0;
        else { sp = fp + sizeof pair; if (nfp && nfp <= fp) break; fp = nfp; }
        pc = next;
    }
    return STATUS_SUCCESS;
}

/* the numbers of PhFormat: the C library of Windows XP has no locale objects, and this routine of the newer one is internal to it */
static int no_locale;
_locale_t __cdecl _create_locale(int category, const char *name) { return (_locale_t)&no_locale; }
errno_t __cdecl __acrt_fp_format(double const *value, char *out, size_t size, char *scratch, size_t scratch_size, int format, int precision, UINT64 options, _locale_t locale)
{
    static char sep; char f[5] = { '%', '.', '*', (char)format, 0 }, *p;
    if (!sep) { char t[8] = "."; GetLocaleInfoA(LOCALE_USER_DEFAULT, LOCALE_SDECIMAL, t, sizeof t); sep = t[0]; }
    if (_snprintf(out, size - 1, f, precision, *value) < 0) { out[0] = 0; return ERANGE; }
    out[size - 1] = 0;
    for (p = out; *p; ++p) if (*p == '.') { *p = sep; break; }
    return 0;
}

/* a merge sort, as the order of equal rows is then the one they came in */
void __cdecl qsort_s(void *base, size_t count, size_t size, int (__cdecl *compare)(void *, const void *, const void *), void *context)
{
    char *a = base, *b, *from, *to, *t; size_t width, i, l, r, le, re;
    if (count < 2 || !(b = HeapAlloc(GetProcessHeap(), 0, count * size))) return;
    from = a; to = b;
    for (width = 1; width < count; width *= 2) {
        char *d = to;
        for (i = 0; i < count; i += 2 * width) {
            l = i; le = min(i + width, count); r = le; re = min(i + 2 * width, count);
            while (l < le || r < re) {
                char *s = r >= re || (l < le && compare(context, from + l * size, from + r * size) <= 0) ? from + l++ * size : from + r++ * size;
                memcpy(d, s, size); d += size;
            }
        }
        t = from; from = to; to = t;
    }
    if (from != a) memcpy(a, from, count * size);
    HeapFree(GetProcessHeap(), 0, b);
}

static BOOL WINAPI alpha_blend(HDC d, int x, int y, int w, int h, HDC s, int sx, int sy, int sw, int sh, BLENDFUNCTION f) { return AlphaBlend(d, x, y, w, h, s, sx, sy, sw, sh, f); }
BOOL (WINAPI *__imp_GdiAlphaBlend)(HDC, int, int, int, int, HDC, int, int, int, int, BLENDFUNCTION) = alpha_blend;

/* (of Windows Vista: CoCreateInstance fails, and the older dialogs are used) */
const GUID CLSID_FileOpenDialog = {0xdc1c5a9c, 0xe88a, 0x4dde, {0xa5, 0xa1, 0x60, 0xf8, 0x2a, 0x20, 0xae, 0xf7}};
const GUID CLSID_FileSaveDialog = {0xc0b4e2f3, 0xba21, 0x4773, {0x8d, 0xba, 0x33, 0x5e, 0xc9, 0x46, 0xeb, 0x8b}};
const GUID IID_IFileDialog = {0x42f85136, 0xdb7e, 0x439c, {0x85, 0xf1, 0xe4, 0x07, 0x5d, 0x13, 0x5f, 0xc8}};

#ifdef _M_ARM64
/* (the compiler calls these for ARMv8.0) */
#pragma comment(linker, "/alternatename:_interlockedbittestandset=pixp_bts")
#pragma comment(linker, "/alternatename:_interlockedbittestandreset=pixp_btr")
#pragma comment(linker, "/alternatename:_interlockedbittestandset64=pixp_bts64")
unsigned char pixp_bts(long volatile *p, long n) { long m = 1L << (n & 31); return (InterlockedOr(p + (n >> 5), m) & m) != 0; }
unsigned char pixp_btr(long volatile *p, long n) { long m = 1L << (n & 31); return (InterlockedAnd(p + (n >> 5), ~m) & m) != 0; }
unsigned char pixp_bts64(__int64 volatile *p, __int64 n) { __int64 m = 1LL << (n & 63); return (InterlockedOr64(p + (n >> 6), m) & m) != 0; }
#endif

/* The name of the exported function at or before an address of a process. The tables of the last modules asked for are kept. */
typedef struct { ULONG64 base; ULONG stamp, size, funcs, names; ULONG *func, *name; USHORT *ord; char *text; ULONG text_rva, text_size; } EXPORTS;
static EXPORTS kept[32];
static ULONG kept_next;
static CRITICAL_SECTION kept_lock;
static PH_INITONCE kept_once = PH_INITONCE_INIT;
static BOOL rd(HANDLE p, ULONG64 at, PVOID to, SIZE_T n) { SIZE_T k; return ReadProcessMemory(p, (PVOID)(ULONG_PTR)at, to, n, &k) && k == n; }
static PVOID rda(HANDLE p, ULONG64 at, SIZE_T n)
{
    PVOID b = n && n < 0x1000000 ? HeapAlloc(GetProcessHeap(), 0, n + 1) : NULL;
    if (b && !rd(p, at, b, n)) { HeapFree(GetProcessHeap(), 0, b); return NULL; }
    if (b) ((char *)b)[n] = 0;
    return b;
}
static void drop(EXPORTS *e)
{
    if (e->func) HeapFree(GetProcessHeap(), 0, e->func);
    if (e->name) HeapFree(GetProcessHeap(), 0, e->name);
    if (e->ord) HeapFree(GetProcessHeap(), 0, e->ord);
    if (e->text) HeapFree(GetProcessHeap(), 0, e->text);
    memset(e, 0, sizeof *e);
}
ULONG PixpExportName(HANDLE ProcessHandle, ULONG64 Base, ULONG64 Address, PWSTR Name, ULONG Size, PULONG64 Displacement)
{
    IMAGE_DOS_HEADER dos; IMAGE_NT_HEADERS nt; IMAGE_EXPORT_DIRECTORY dir; EXPORTS *e = NULL; ULONG i, best = (ULONG)-1, rva = (ULONG)(Address - Base), at, n = 0;
    if (!Base || !rd(ProcessHandle, Base, &dos, sizeof dos) || dos.e_magic != IMAGE_DOS_SIGNATURE || !rd(ProcessHandle, Base + dos.e_lfanew, &nt, sizeof nt) || nt.OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR_MAGIC) return 0;
    if (PhBeginInitOnce(&kept_once)) { InitializeCriticalSection(&kept_lock); PhEndInitOnce(&kept_once); }
    EnterCriticalSection(&kept_lock);
    for (i = 0; i < RTL_NUMBER_OF(kept); ++i) if (kept[i].base == Base && kept[i].stamp == nt.FileHeader.TimeDateStamp && kept[i].size == nt.OptionalHeader.SizeOfImage) e = &kept[i];
    if (!e) {
        IMAGE_DATA_DIRECTORY *d = &nt.OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT];
        e = &kept[kept_next++ % RTL_NUMBER_OF(kept)]; drop(e);
        e->base = Base; e->stamp = nt.FileHeader.TimeDateStamp; e->size = nt.OptionalHeader.SizeOfImage;
        if (d->VirtualAddress && rd(ProcessHandle, Base + d->VirtualAddress, &dir, sizeof dir) && dir.NumberOfFunctions < 0x20000 && dir.NumberOfNames < 0x20000) {
            e->func = rda(ProcessHandle, Base + dir.AddressOfFunctions, dir.NumberOfFunctions * 4); e->name = rda(ProcessHandle, Base + dir.AddressOfNames, dir.NumberOfNames * 4);
            e->ord = rda(ProcessHandle, Base + dir.AddressOfNameOrdinals, dir.NumberOfNames * 2); e->text = rda(ProcessHandle, Base + d->VirtualAddress, d->Size);
            e->text_rva = d->VirtualAddress; e->text_size = d->Size; e->funcs = dir.NumberOfFunctions; e->names = dir.NumberOfNames;
        }
    }
    if (e->func && e->name && e->ord && e->text) {
        ULONG found = 0;
        for (i = 0; i < e->names; ++i) {
            if (e->ord[i] >= e->funcs) continue;
            at = e->func[e->ord[i]] & ~(sizeof(PVOID) == 4 ? 1 : 0);
            if (!at || at > rva || (at >= e->text_rva && at < e->text_rva + e->text_size)) continue; /* (the last: forwarded to another module) */
            if (best == (ULONG)-1 || at > found) { best = i; found = at; }
        }
        if (best != (ULONG)-1 && e->name[best] >= e->text_rva && e->name[best] < e->text_rva + e->text_size) {
            const char *t = e->text + (e->name[best] - e->text_rva);
            while (t[n] && n + 1 < Size) { Name[n] = (UCHAR)t[n]; ++n; }
            Name[n] = 0; *Displacement = rva - found;
        }
    }
    LeaveCriticalSection(&kept_lock);
    return n;
}

/* The connections with their processes: what netstat -o uses on Windows XP. (IPv6: AllocateAndGetTcpExTable2FromStack knows no processes there) */
typedef struct { DWORD state, laddr, lport, raddr, rport, pid; } TCPEX;
typedef struct { DWORD laddr, lport, pid; } UDPEX;
typedef DWORD (WINAPI *FROMSTACK)(PVOID *table, BOOL order, HANDLE heap, DWORD zero, DWORD family);
static DWORD *from_stack(const char *name)
{
    FROMSTACK f = (FROMSTACK)GetProcAddress(GetModuleHandleW(L"iphlpapi.dll"), name); PVOID t = NULL;
    return f && f(&t, TRUE, GetProcessHeap(), 0, AF_INET) == NO_ERROR ? t : NULL;
}
DWORD WINAPI PixpGetExtendedTcpTable(PVOID Table, PDWORD Size, BOOL Order, ULONG Family, ULONG Class, ULONG Reserved)
{
    DWORD *t, n, i, need; MIB_TCPTABLE_OWNER_MODULE *o = Table; TCPEX *r;
    if (Family != AF_INET || Class != TCP_TABLE_OWNER_MODULE_ALL) { *Size = 0; return ERROR_NOT_SUPPORTED; }
    if (!(t = from_stack("AllocateAndGetTcpExTableFromStack"))) { *Size = 0; return ERROR_NOT_SUPPORTED; }
    n = t[0]; r = (TCPEX *)(t + 1); need = FIELD_OFFSET(MIB_TCPTABLE_OWNER_MODULE, table) + n * sizeof(MIB_TCPROW_OWNER_MODULE);
    if (!Table || *Size < need) { *Size = need + 16 * sizeof(MIB_TCPROW_OWNER_MODULE); HeapFree(GetProcessHeap(), 0, t); return ERROR_INSUFFICIENT_BUFFER; }
    memset(Table, 0, need); o->dwNumEntries = n;
    for (i = 0; i < n; ++i) {
        o->table[i].dwState = r[i].state; o->table[i].dwLocalAddr = r[i].laddr; o->table[i].dwLocalPort = r[i].lport;
        o->table[i].dwOwningPid = r[i].pid;
        if (r[i].state != MIB_TCP_STATE_LISTEN) { o->table[i].dwRemoteAddr = r[i].raddr; o->table[i].dwRemotePort = r[i].rport; } /* (random there) */
    }
    HeapFree(GetProcessHeap(), 0, t);
    return NO_ERROR;
}
DWORD WINAPI PixpGetExtendedUdpTable(PVOID Table, PDWORD Size, BOOL Order, ULONG Family, ULONG Class, ULONG Reserved)
{
    DWORD *t, n, i, need; MIB_UDPTABLE_OWNER_MODULE *o = Table; UDPEX *r;
    if (Family != AF_INET || Class != UDP_TABLE_OWNER_MODULE) { *Size = 0; return ERROR_NOT_SUPPORTED; }
    if (!(t = from_stack("AllocateAndGetUdpExTableFromStack"))) { *Size = 0; return ERROR_NOT_SUPPORTED; }
    n = t[0]; r = (UDPEX *)(t + 1); need = FIELD_OFFSET(MIB_UDPTABLE_OWNER_MODULE, table) + n * sizeof(MIB_UDPROW_OWNER_MODULE);
    if (!Table || *Size < need) { *Size = need + 16 * sizeof(MIB_UDPROW_OWNER_MODULE); HeapFree(GetProcessHeap(), 0, t); return ERROR_INSUFFICIENT_BUFFER; }
    memset(Table, 0, need); o->dwNumEntries = n;
    for (i = 0; i < n; ++i) { o->table[i].dwLocalAddr = r[i].laddr; o->table[i].dwLocalPort = r[i].lport; o->table[i].dwOwningPid = r[i].pid; }
    HeapFree(GetProcessHeap(), 0, t);
    return NO_ERROR;
}
