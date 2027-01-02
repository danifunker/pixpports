/* main.c: vlc.exe for PiXPSP1, after VLC's own bin/winvlc.c: the same start, without what Windows XP has not */
#include "config.h"
#define UNICODE
#include <vlc/vlc.h>
#include <windows.h>
#include <shellapi.h>
#include <stdio.h>
#include <fcntl.h>
#include <io.h>
static char *utf8(const wchar_t *w)
{
    int n = WideCharToMultiByte(CP_UTF8, 0, w, -1, NULL, 0, NULL, NULL); char *s = malloc(n);
    if (s) WideCharToMultiByte(CP_UTF8, 0, w, -1, s, n, NULL, NULL);
    return s;
}
int main(void)
{
    int argc, i, j = 0; wchar_t **w = CommandLineToArgvW(GetCommandLineW(), &argc); const char **argv; libvlc_instance_t *vlc;
    if (!w || !(argv = calloc(argc + 2, sizeof *argv))) return 1;
    SetErrorMode(SEM_FAILCRITICALERRORS); _setmode(_fileno(stdin), _O_BINARY);
    argv[j++] = "--no-ignore-config";
    for (i = 1; i < argc; i++) argv[j++] = utf8(w[i]);
    vlc = libvlc_new(j, argv);
    if (!vlc) { MessageBoxW(NULL, L"VLC media player could not start.\nEither the command line options were invalid or no plugins were found.\n", L"VLC media player", MB_OK | MB_ICONERROR); return 1; }
    libvlc_set_app_id(vlc, "org.VideoLAN.VLC", VERSION, "vlc"); libvlc_set_user_agent(vlc, "VLC media player", "VLC/" VERSION);
    libvlc_add_intf(vlc, "hotkeys,none"); libvlc_add_intf(vlc, "globalhotkeys,none"); libvlc_add_intf(vlc, NULL);
    libvlc_playlist_play(vlc, -1, 0, NULL); libvlc_wait(vlc); libvlc_release(vlc);
    return 0;
}
