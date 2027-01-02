; dosbox.nsi: the installer of DOSBox for PiXPSP1 (build-sdk.sh of ../../dosbox makes the program)
!define APP "DOSBox"
!define VER "r4494"
!define PUBLISHER "The DOSBox Team (PiXPSP1 port: pixpports)"
!define LICENSE "${DOS}/COPYING"
!define MUI_FINISHPAGE_RUN "$INSTDIR\dosbox.exe"
!include pixp.nsh

Section "DOSBox" SecMain
    SectionIn RO
    SetShellVarContext all
    SetOutPath "$INSTDIR"
    File "${SRC}/dosbox.exe"
    SetOverwrite off
    File "${DOS}/dosbox.conf"
    SetOverwrite on
    File /oname=README.txt "${DOS}/README"
    File /oname=COPYING.txt "${DOS}/COPYING"
    File /oname=AUTHORS.txt "${DOS}/AUTHORS"
    File /oname=THANKS.txt "${DOS}/THANKS"
    File "${DOS}/README.PIXP.md"
    SetOutPath "$INSTDIR\licenses"
    File "${SRC}/licenses/*.txt"
    SetOutPath "$INSTDIR"
    ; (DOSBox reads the dosbox.conf of the directory it is started in: the shortcuts start it in its own)
    CreateDirectory "$SMPROGRAMS\DOSBox"
    CreateShortCut "$SMPROGRAMS\DOSBox\DOSBox.lnk" "$INSTDIR\dosbox.exe"
    CreateShortCut "$SMPROGRAMS\DOSBox\DOSBox settings.lnk" "$WINDIR\notepad.exe" '"$INSTDIR\dosbox.conf"'
    CreateShortCut "$SMPROGRAMS\DOSBox\DOSBox manual.lnk" "$WINDIR\notepad.exe" '"$INSTDIR\README.txt"'
    !insertmacro PIXP_REGISTER "dosbox.exe"
SectionEnd
Section "Entry in folder menus" SecMenu
    WriteRegStr HKLM "Software\Classes\Directory\shell\DOSBox" "" "Open in &DOSBox"
    WriteRegStr HKLM "Software\Classes\Directory\shell\DOSBox\command" "" '"$INSTDIR\dosbox.exe" "%1" -conf "$INSTDIR\dosbox.conf"'
SectionEnd
Section /o "Shortcut on the desktop" SecDesk
    SetShellVarContext all
    SetOutPath "$INSTDIR"
    CreateShortCut "$DESKTOP\DOSBox.lnk" "$INSTDIR\dosbox.exe"
SectionEnd
!insertmacro MUI_FUNCTION_DESCRIPTION_BEGIN
!insertmacro MUI_DESCRIPTION_TEXT ${SecMain} "The emulator, its manual and its settings."
!insertmacro MUI_DESCRIPTION_TEXT ${SecMenu} "Starts DOSBox with a folder as drive C: from the right-click menu of the folder."
!insertmacro MUI_DESCRIPTION_TEXT ${SecDesk} "An icon on the desktop of every user."
!insertmacro MUI_FUNCTION_DESCRIPTION_END

Section "Uninstall"
    SetShellVarContext all
    Delete "$SMPROGRAMS\DOSBox\*.lnk"
    RMDir "$SMPROGRAMS\DOSBox"
    Delete "$DESKTOP\DOSBox.lnk"
    Delete "$INSTDIR\dosbox.exe"
    Delete "$INSTDIR\dosbox.conf"
    Delete "$INSTDIR\README.txt"
    Delete "$INSTDIR\COPYING.txt"
    Delete "$INSTDIR\AUTHORS.txt"
    Delete "$INSTDIR\THANKS.txt"
    Delete "$INSTDIR\README.PIXP.md"
    Delete "$INSTDIR\stdout.txt"
    Delete "$INSTDIR\stderr.txt"
    Delete "$INSTDIR\licenses\*.txt"
    RMDir "$INSTDIR\licenses"
    Delete "$INSTDIR\uninstall.exe"
    RMDir "$INSTDIR"
    DeleteRegKey HKLM "Software\Classes\Directory\shell\DOSBox"
    DeleteRegKey HKLM "${UNKEY}"
SectionEnd
