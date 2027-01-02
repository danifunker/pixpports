/* gitstart.c: Git's programs begin at wmain (compat/mingw.c), which calls main; the start-up code of ruststdwinnt4 knows main alone.
   Linked with -wrap:main: its call comes here, gets the arguments in Unicode and goes to wmain; that one's goes on to main. */
#include <stdlib.h>
#include <wchar.h>
int wmain(int argc, const wchar_t **argv);
int __real_main(int argc, const char **argv, char **env);
__declspec(dllimport) int __cdecl __wgetmainargs(int *, wchar_t ***, wchar_t ***, int, int *);
int __wrap_main(int argc, const char **argv, char **env)
{
    static int again;
    int n, info = 0;
    wchar_t **wargv, **wenv;
    if (again++) return __real_main(argc, argv, env);
    __wgetmainargs(&n, &wargv, &wenv, 0, &info);
    return wmain(n, (const wchar_t **)wargv);
}

/* (../busybox/src/mingwex.c calls it before the arguments are made; BusyBox expands * in them there, Git does not) */
int _setargv(void) { return 0; }
