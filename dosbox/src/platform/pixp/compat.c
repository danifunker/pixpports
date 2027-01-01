/* What the C run-time of the SDK and sdl.lib leave open between them (the PiXPSP1 port of DOSBox).

   sdl.lib is built with the headers of XP and imports sscanf and fprintf from msvcrt.dll. The headers of the
   SDK's compiler define both inline, in every object that uses them, and the import library would bring them
   in a second time (LNK2005). The pointers the imports go through are therefore defined here, to the inline
   ones: all of the program then has one of each. */
#include <stdio.h>

int (*__imp_sscanf)(const char *, const char *, ...) = sscanf;
int (*__imp_fprintf)(FILE *, const char *, ...) = fprintf;

/* msvcrt.dll has the variable, not the function the headers of today read it with */
extern __declspec(dllimport) char **_imp_environ_;
#pragma comment(linker, "/alternatename:__imp__imp_environ_=__imp__environ")
char ***__cdecl __p__environ(void) { return &_imp_environ_; }
