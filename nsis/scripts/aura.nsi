; aura.nsi: the installer of Aura for PiXPSP1 (build.sh of ../../aura makes the directory)
!define APP "Aura"
!define VER "0.10.0"
!define PUBLISHER "GenSayer, Nathan Ollerenshaw (PiXPSP1 port: pixpports)"
!define LICENSE "${SRC}/COPYING.txt"
!define MUI_FINISHPAGE_RUN "$INSTDIR\Aura.exe"
!include pixp.nsh

Section "Aura" SecMain
    SectionIn RO
    SetShellVarContext all
    SetOutPath "$INSTDIR"
    File "${SRC}/Aura.exe"
    File "${SRC}/COPYING.txt"
    File "${SRC}/README.PIXP.md"
    File /r "${SRC}/assets"
    SetOutPath "$INSTDIR\licenses"
    File "${SRC}/licenses/*.txt"
    SetOutPath "$INSTDIR"
    CreateShortCut "$SMPROGRAMS\Aura.lnk" "$INSTDIR\Aura.exe"
    WriteRegStr HKLM "Software\Classes\Applications\Aura.exe\shell\open\command" "" '"$INSTDIR\Aura.exe" "%1"'
    !insertmacro PIXP_REGISTER "Aura.exe"
SectionEnd
Section /o "Shortcut on the desktop" SecDesk
    SetShellVarContext all
    CreateShortCut "$DESKTOP\Aura.lnk" "$INSTDIR\Aura.exe"
SectionEnd
!insertmacro MUI_FUNCTION_DESCRIPTION_BEGIN
!insertmacro MUI_DESCRIPTION_TEXT ${SecMain} "The browser and its fonts. To make it the default browser: Preferences, in Aura."
!insertmacro MUI_DESCRIPTION_TEXT ${SecDesk} "An icon on the desktop of every user."
!insertmacro MUI_FUNCTION_DESCRIPTION_END

; (the profile, in Application Data\Aura of each user, stays: bookmarks, history, cookies)
Section "Uninstall"
    SetShellVarContext all
    Delete "$SMPROGRAMS\Aura.lnk"
    Delete "$DESKTOP\Aura.lnk"
    Delete "$INSTDIR\Aura.exe"
    Delete "$INSTDIR\COPYING.txt"
    Delete "$INSTDIR\README.PIXP.md"
    Delete "$INSTDIR\licenses\*.txt"
    Delete "$INSTDIR\uninstall.exe"
    RMDir /r "$INSTDIR\assets"
    RMDir "$INSTDIR\licenses"
    RMDir "$INSTDIR"
    DeleteRegKey HKLM "Software\Classes\Applications\Aura.exe"
    DeleteRegKey HKLM "${UNKEY}"
SectionEnd
