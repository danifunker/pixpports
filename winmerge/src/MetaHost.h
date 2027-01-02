/* MetaHost.h: what WinMerge names of the .NET Framework 4, which PiXPSP1 has not: enough to compile. CLRCreateInstance of mscoree.dll fails
   there, and WinMerge says so where a feature wants it (Excel and SQLite comparison). */
#pragma once
#include <unknwn.h>
struct __declspec(uuid("D332DB9E-B9B3-4125-8207-A14884F53216")) ICLRMetaHost : IUnknown { virtual HRESULT __stdcall GetRuntime(LPCWSTR, REFIID, void **) = 0; };
struct __declspec(uuid("BD39D1D2-BA2F-486a-89B0-B4B0CB466891")) ICLRRuntimeInfo : IUnknown {
    virtual HRESULT __stdcall GetVersionString(LPWSTR, DWORD *) = 0;
    virtual HRESULT __stdcall GetRuntimeDirectory(LPWSTR, DWORD *) = 0;
    virtual HRESULT __stdcall IsLoaded(HANDLE, BOOL *) = 0;
    virtual HRESULT __stdcall LoadErrorString(UINT, LPWSTR, DWORD *, LONG) = 0;
    virtual HRESULT __stdcall LoadLibrary(LPCWSTR, HMODULE *) = 0;
    virtual HRESULT __stdcall GetProcAddress(LPCSTR, LPVOID *) = 0;
    virtual HRESULT __stdcall GetInterface(REFCLSID, REFIID, LPVOID *) = 0;
};
/* (never reached without the above: the calls WinMerge makes, not the whole interfaces) */
struct __declspec(uuid("862FFC36-9C5E-4B0A-9F5D-1F2A3B4C5D01")) ICLRControl : IUnknown { virtual HRESULT __stdcall GetCLRManager(REFIID, void **) = 0; };
struct __declspec(uuid("862FFC36-9C5E-4B0A-9F5D-1F2A3B4C5D02")) ICLRTaskManager : IUnknown { virtual HRESULT __stdcall SetUILocale(LCID) = 0; };
struct __declspec(uuid("862FFC36-9C5E-4B0A-9F5D-1F2A3B4C5D03")) ICLRRuntimeHost : IUnknown {
    virtual HRESULT __stdcall Start() = 0;
    virtual HRESULT __stdcall GetCLRControl(ICLRControl **) = 0;
    virtual HRESULT __stdcall ExecuteInDefaultAppDomain(LPCWSTR, LPCWSTR, LPCWSTR, LPCWSTR, DWORD *) = 0;
};
static const CLSID CLSID_CLRMetaHost = {0x9280188d, 0x0e8e, 0x4867, {0xb3, 0x0c, 0x7f, 0xa8, 0x38, 0x84, 0xe8, 0xde}};
static const CLSID CLSID_CLRRuntimeHost = {0x90f1a06e, 0x7712, 0x4762, {0x86, 0xb5, 0x7a, 0x5e, 0xba, 0x6b, 0xdb, 0x02}};
