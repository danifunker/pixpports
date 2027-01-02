# build-exe.sh: run by a64.sh in out/<port>/exe: pixpmon.exe for the port, against the kit of Windows XP
set -e
rc -nologo -fopixpmon.res window.rc
cl -nologo -O2 -Gy -GS- -MD -W3 -wd4996 -wd4018 -DUNICODE -D_UNICODE -D_WIN32_WINNT=0x0501 -DWINVER=0x0501 -D_WIN32_IE=0x0600 window.c pixpmon.res -Fepixpmon.exe \
    -link -opt:ref -opt:icf -subsystem:windows,5.01 user32.lib gdi32.lib comctl32.lib comdlg32.lib shell32.lib shlwapi.lib advapi32.lib kernel32.lib
