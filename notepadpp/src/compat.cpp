/* compat.cpp: what Notepad++ 7.9.2 asks for and the SDK of PiXPSP1 has not */
#include <windows.h>
#include <xthreads.h>

/* std::mutex: the library's own rests on the slim locks of Windows Vista. Here the first use makes a critical section
   and puts its address in the storage of the mutex, which the constructor (constexpr) leaves zero; a mutex lives as
   long as the program, or close to it, so that the section is not freed */
static CRITICAL_SECTION *section(_Mtx_t m)
{
    void *volatile *p = reinterpret_cast<void *volatile *>(reinterpret_cast<char *>(m) + 8);
    void *s = *p;
    if (!s) {
        CRITICAL_SECTION *n = new CRITICAL_SECTION;
        InitializeCriticalSection(n);
        s = InterlockedCompareExchangePointer(p, n, nullptr);
        if (s) { DeleteCriticalSection(n); delete n; } else s = n;
    }
    return static_cast<CRITICAL_SECTION *>(s);
}
extern "C" {
_Thrd_result __cdecl _Mtx_lock(_Mtx_t m) noexcept { EnterCriticalSection(section(m)); return _Thrd_result::_Success; }
_Thrd_result __cdecl _Mtx_trylock(_Mtx_t m) noexcept { return TryEnterCriticalSection(section(m)) ? _Thrd_result::_Success : _Thrd_result::_Busy; }
_Thrd_result __cdecl _Mtx_unlock(_Mtx_t m) noexcept { LeaveCriticalSection(section(m)); return _Thrd_result::_Success; }
}

/* the clock of Windows 8 (std::chrono, through the C++ library): the one XP has */
static void WINAPI system_time(LPFILETIME t) { GetSystemTimeAsFileTime(t); }
extern "C" void (WINAPI *__imp_GetSystemTimePreciseAsFileTime)(LPFILETIME) = system_time;

#ifndef SCI_LEXER
#include <stdlib.h>
#include <wchar.h>
#include <eh.h>
/* the numeric sort reads its numbers in the "en-US" locale; msvcrt.dll of XP has no locale objects. wcstod reads them
   in the locale of the program, which is "C" (nothing here calls setlocale): the same point */
static int no_locale;
extern "C" _locale_t __cdecl _create_locale(int, const char *) { return reinterpret_cast<_locale_t>(&no_locale); }
extern "C" void __cdecl _free_locale(_locale_t) {}
extern "C" double __cdecl _wcstod_l(const wchar_t *s, wchar_t **end, _locale_t) { return wcstod(s, end); }
#ifdef _M_ARM
extern "C" double __cdecl _wtof(const wchar_t *s) { return wcstod(s, nullptr); }
#endif
#endif

// localeconv: the C++ library reads the wide strings at the end of the structure, which the msvcrt.dll of Windows XP
// has not got (its structure ends before them). This one is the system's with those added.
#include <locale.h>
#include <stdlib.h>
extern "C" lconv* __cdecl localeconv() {
    typedef lconv*(__cdecl * Fn)();
    static Fn real;
    if (!real) real = reinterpret_cast<Fn>(GetProcAddress(GetModuleHandleW(L"msvcrt.dll"), "localeconv"));
    static lconv out;
    static wchar_t text[8][32];
    const lconv* in = real();
    lconv l = {};
    memcpy(&l, in, offsetof(lconv, _W_decimal_point));
    const char* from[8] = {in->decimal_point, in->thousands_sep, in->int_curr_symbol, in->currency_symbol,
        in->mon_decimal_point, in->mon_thousands_sep, in->positive_sign, in->negative_sign};
    wchar_t** to[8] = {&l._W_decimal_point, &l._W_thousands_sep, &l._W_int_curr_symbol, &l._W_currency_symbol,
        &l._W_mon_decimal_point, &l._W_mon_thousands_sep, &l._W_positive_sign, &l._W_negative_sign};
    for (int i = 0; i < 8; ++i) {
        wchar_t w[32] = {};
        if (from[i] && mbstowcs(w, from[i], 31) == static_cast<size_t>(-1)) w[0] = 0;
        memcpy(text[i], w, sizeof w);
        *to[i] = text[i];
    }
    out = l;
    return &out;
}
