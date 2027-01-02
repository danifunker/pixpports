/* atlbase.h: the little of ATL 7 that WinDirStat uses, over MFC 4.2 (afxconv.h has the string conversions) */
#pragma once
#include <afxconv.h>
template<class T> class CComPtr {
public:
    T *p;
    CComPtr() : p(0) {}
    CComPtr(T *q) : p(q) { if (p) p->AddRef(); }
    CComPtr(const CComPtr<T> &q) : p(q.p) { if (p) p->AddRef(); }
    ~CComPtr() { if (p) p->Release(); }
    void Release() { T *q = p; p = 0; if (q) q->Release(); }
    operator T *() const { return p; }
    T &operator*() const { return *p; }
    T **operator&() { ASSERT(p == 0); return &p; }
    T *operator->() const { return p; }
    T *operator=(T *q) { if (q) q->AddRef(); if (p) p->Release(); p = q; return q; }
    T *operator=(const CComPtr<T> &q) { return operator=(q.p); }
    bool operator!() const { return p == 0; }
    HRESULT CoCreateInstance(REFCLSID c, LPUNKNOWN outer = 0, DWORD ctx = CLSCTX_ALL) { return ::CoCreateInstance(c, outer, ctx, __uuidof(T), (void **)&p); }
};
