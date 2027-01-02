; legcon.nsi: the installer of legcon for PiXPSP1 (build.sh of ../../legcon makes the directory)
!define APP "legcon"
!define VER "0.1.0"
!define PUBLISHER "legcon (PiXPSP1 port: pixpports)"
!define LICENSE "${SRC}/COPYING.txt"
!define MUI_FINISHPAGE_RUN "$INSTDIR\legcon.exe"
!include pixp.nsh

Section "legcon" SecMain
    SectionIn RO
    SetShellVarContext all
    SetOutPath "$INSTDIR"
    File "${SRC}/legcon.exe"
    File "${SRC}/lc.exe"
    File "${SRC}/COPYING.txt"
    File "${SRC}/README.PIXP.md"
    SetOutPath "$INSTDIR\licenses"
    File "${SRC}/licenses/*.txt"
    SetOutPath "$INSTDIR"
    CreateShortCut "$SMPROGRAMS\legcon.lnk" "$INSTDIR\legcon.exe"
    !insertmacro PIXP_REGISTER "legcon.exe"
SectionEnd
Section /o "Shortcut on the desktop" SecDesk
    SetShellVarContext all
    CreateShortCut "$DESKTOP\legcon.lnk" "$INSTDIR\legcon.exe"
SectionEnd
!insertmacro MUI_FUNCTION_DESCRIPTION_BEGIN
!insertmacro MUI_DESCRIPTION_TEXT ${SecMain} "The program, and lc for the command line."
!insertmacro MUI_DESCRIPTION_TEXT ${SecDesk} "An icon on the desktop of every user."
!insertmacro MUI_FUNCTION_DESCRIPTION_END

; (the machines and keys the user saved, in Application Data, stay)
Section "Uninstall"
    SetShellVarContext all
    Delete "$SMPROGRAMS\legcon.lnk"
    Delete "$DESKTOP\legcon.lnk"
    Delete "$INSTDIR\legcon.exe"
    Delete "$INSTDIR\lc.exe"
    Delete "$INSTDIR\COPYING.txt"
    Delete "$INSTDIR\README.PIXP.md"
    Delete "$INSTDIR\licenses\*.txt"
    Delete "$INSTDIR\uninstall.exe"
    RMDir "$INSTDIR\licenses"
    RMDir "$INSTDIR"
    DeleteRegKey HKLM "${UNKEY}"
SectionEnd
