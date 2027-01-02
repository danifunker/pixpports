; app.nsi: the installer of a program that is one directory and a shortcut, for PiXPSP1. Beside what pixp.nsh is given, makensis gets APP, VER,
; PUBLISHER, LICENSE, EXE (the program the shortcut starts), ABOUT (a line for the components page), FILES (Delete and RMDir lines of all that is
; installed, by ../make-installers.sh) and perhaps FOR (a word on the settings that stay)
!if "${EXE}" != "sqlite3.exe"
!define MUI_FINISHPAGE_RUN "$INSTDIR\${EXE}"
!endif
!include pixp.nsh

Section "${APP}" SecMain
    SectionIn RO
    SetShellVarContext all
    SetOutPath "$INSTDIR"
    File /r /x *.log "${SRC}/*"
    CreateShortCut "$SMPROGRAMS\${APP}.lnk" "$INSTDIR\${EXE}"
!if "${APP}" == "Git Bash"
    CreateShortCut "$SMPROGRAMS\${APP}.lnk" "$INSTDIR\${EXE}" "" "$INSTDIR\bin\sh.exe"
    WriteRegStr HKLM "Software\Classes\Folder\shell\gitbash" "" "Git Bash Here"
    WriteRegStr HKLM "Software\Classes\Folder\shell\gitbash\command" "" '"$INSTDIR\${EXE}" "%1"'
!endif
    !insertmacro PIXP_REGISTER "${EXE}"
SectionEnd
Section /o "Shortcut on the desktop" SecDesk
    SetShellVarContext all
    SetOutPath "$INSTDIR"
    CreateShortCut "$DESKTOP\${APP}.lnk" "$INSTDIR\${EXE}"
SectionEnd
!insertmacro MUI_FUNCTION_DESCRIPTION_BEGIN
!insertmacro MUI_DESCRIPTION_TEXT ${SecMain} "${ABOUT}"
!insertmacro MUI_DESCRIPTION_TEXT ${SecDesk} "An icon on the desktop of every user."
!insertmacro MUI_FUNCTION_DESCRIPTION_END

; (what the user made and set stays; the directory goes when nothing else is in it)
Section "Uninstall"
    SetShellVarContext all
    Delete "$SMPROGRAMS\${APP}.lnk"
    Delete "$DESKTOP\${APP}.lnk"
!if "${APP}" == "Git Bash"
    DeleteRegKey HKLM "Software\Classes\Folder\shell\gitbash"
!endif
    Delete "$INSTDIR\uninstall.exe"
    !include "${FILES}"
    RMDir "$INSTDIR"
    DeleteRegKey HKLM "${UNKEY}"
SectionEnd
