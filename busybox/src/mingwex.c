/* mingwex.c: functions MinGW's libraries have and msvcrt.dll has not */
#include <getopt.h>
#pragma section(".CRT$XCU", read)
int _dowildcard;    /* (MinGW's start-up would expand * in arguments when it is set; the start-up here never does) */
int ffs(int i) { int n = 1; if (!i) return 0; while (!(i & 1)) { i = (unsigned)i >> 1; n++; } return n; }
int usleep(unsigned us) { Sleep((us + 999) / 1000); return 0; }
int ftruncate(int fd, off_t size) { int e = _chsize_s(fd, size); if (e) errno = e; return e ? -1 : 0; }
int vasprintf(char **out, const char *fmt, va_list ap)
{
    va_list aq; int n;
    va_copy(aq, ap); n = vsnprintf(NULL, 0, fmt, aq); va_end(aq);
    *out = n < 0 ? NULL : malloc(n + 1);
    return *out ? vsnprintf(*out, n + 1, fmt, ap) : -1;
}
char *strtok_r(char *s, const char *sep, char **save)
{
    if (!s) s = *save;
    s += strspn(s, sep); if (!*s) { *save = s; return NULL; }
    *save = s + strcspn(s, sep); if (**save) *(*save)++ = 0;
    return s;
}
char *dirname(char *p)
{
    char *root = p, *e;
    if (!p || !*p) return ".";
    if (p[1] == ':') root = p + 2;
    for (e = p + strlen(p); e > root + 1 && (e[-1] == '/' || e[-1] == '\\'); e--) ;
    for (; e > root && e[-1] != '/' && e[-1] != '\\'; e--) ;
    if (e == root) { if (root == p) return "."; *root = 0; return p; }
    for (; e > root + 1 && (e[-1] == '/' || e[-1] == '\\'); e--) ;
    *e = 0; return p;
}
/* files are binary where not said otherwise: MinGW's start-up gives msvcrt.dll the program's _fmode, XP's does not */
static void binmode(void)
{
    int *m = (int *)GetProcAddress(GetModuleHandleA("msvcrt.dll"), "_fmode");
    if (m) *m = _O_BINARY;
}
__declspec(allocate(".CRT$XCU")) __attribute__((used)) void (*pixp_binmode)(void) = binmode;
/* wildcards in arguments from cmd.exe: the start-up passes 0 to __getmainargs, whatever _dowildcard says (linked with
   -wrap:__getmainargs). _setargv is BusyBox's: it expands them, but not in programs that its own shell starts */
int __cdecl __real___getmainargs(int *, char ***, char ***, int, int *);
int _setargv(void);
int __cdecl __wrap___getmainargs(int *argc, char ***argv, char ***envp, int wild, int *info)
{
    _setargv();
    return __real___getmainargs(argc, argv, envp, _dowildcard, info);
}
