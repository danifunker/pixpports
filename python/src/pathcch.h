/* pathcch.h: the three functions of Windows 8's pathcch.dll that Python calls (pyxp.c) */
#pragma once
#define PATHCCH_ALLOW_LONG_PATHS 1
HRESULT WINAPI PathCchCombineEx(wchar_t *out, size_t n, const wchar_t *a, const wchar_t *b, ULONG flags);
HRESULT WINAPI PathCchCanonicalizeEx(wchar_t *out, size_t n, const wchar_t *in, ULONG flags);
HRESULT WINAPI PathCchSkipRoot(const wchar_t *path, const wchar_t **end);
