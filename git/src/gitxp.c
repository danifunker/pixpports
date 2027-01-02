/* gitxp.c: see gitxp.h */
#include "gitxp.h"
#define ASK(name) (name##_t)(void *)GetProcAddress(GetModuleHandleA("kernel32.dll"), #name)
#define NONE(r) (SetLastError(ERROR_CALL_NOT_IMPLEMENTED), (r))
#undef GetCurrentConsoleFontEx
#undef SetFileInformationByHandle
#undef CreateSymbolicLinkW
#undef GetFinalPathNameByHandleW
#undef InitializeProcThreadAttributeList
#undef UpdateProcThreadAttribute
#undef DeleteProcThreadAttributeList
typedef BOOL (WINAPI *GetCurrentConsoleFontEx_t)(HANDLE, BOOL, CONSOLE_FONT_INFOEX *);
typedef BOOL (WINAPI *SetFileInformationByHandle_t)(HANDLE, int, void *, DWORD);
typedef BOOLEAN (WINAPI *CreateSymbolicLinkW_t)(const WCHAR *, const WCHAR *, DWORD);
typedef DWORD (WINAPI *GetFinalPathNameByHandleW_t)(HANDLE, WCHAR *, DWORD, DWORD);
typedef BOOL (WINAPI *InitializeProcThreadAttributeList_t)(void *, DWORD, DWORD, SIZE_T *);
typedef BOOL (WINAPI *UpdateProcThreadAttribute_t)(void *, DWORD, DWORD_PTR, void *, SIZE_T, void *, SIZE_T *);
typedef void (WINAPI *DeleteProcThreadAttributeList_t)(void *);
BOOL pixp_GetCurrentConsoleFontEx(HANDLE h, BOOL max, CONSOLE_FONT_INFOEX *f)
{
    GetCurrentConsoleFontEx_t p = ASK(GetCurrentConsoleFontEx);
    if (p) return p(h, max, f);
    f->FontFamily = TMPF_TRUETYPE;      /* (XP cannot say: no warning about the font) */
    return TRUE;
}
BOOL pixp_SetFileInformationByHandle(HANDLE h, int what, void *d, DWORD n)
{
    SetFileInformationByHandle_t p = ASK(SetFileInformationByHandle);
    LONG (WINAPI *set)(HANDLE, void *, void *, ULONG, int) = (void *)GetProcAddress(GetModuleHandleA("ntdll.dll"), "NtSetInformationFile");
    void *io[2];
    if (p) return p(h, what, d, n);
    if (what == FileDispositionInfo && set && set(h, io, d, 1, 13) >= 0) return TRUE;   /* (to be deleted once closed) */
    SetLastError(what == FileDispositionInfo ? ERROR_ACCESS_DENIED : ERROR_INVALID_PARAMETER);  /* (Git then takes the older way to rename) */
    return FALSE;
}
BOOLEAN pixp_CreateSymbolicLinkW(const WCHAR *l, const WCHAR *t, DWORD f) { CreateSymbolicLinkW_t p = ASK(CreateSymbolicLinkW); return p ? p(l, t, f) : NONE(FALSE); }
int pixp_has_final_path(void) { GetFinalPathNameByHandleW_t p = ASK(GetFinalPathNameByHandleW); return p != NULL; }
DWORD pixp_GetFinalPathNameByHandleW(HANDLE h, WCHAR *o, DWORD n, DWORD f) { GetFinalPathNameByHandleW_t p = ASK(GetFinalPathNameByHandleW); return p ? p(h, o, n, f) : NONE(0); }
BOOL pixp_InitializeProcThreadAttributeList(void *l, DWORD n, DWORD f, SIZE_T *s) { InitializeProcThreadAttributeList_t p = ASK(InitializeProcThreadAttributeList); return p ? p(l, n, f, s) : NONE(FALSE); }
BOOL pixp_UpdateProcThreadAttribute(void *l, DWORD f, DWORD_PTR w, void *d, SIZE_T n, void *o, SIZE_T *on) { UpdateProcThreadAttribute_t p = ASK(UpdateProcThreadAttribute); return p ? p(l, f, w, d, n, o, on) : NONE(FALSE); }
void pixp_DeleteProcThreadAttributeList(void *l) { DeleteProcThreadAttributeList_t p = ASK(DeleteProcThreadAttributeList); if (p) p(l); }
