; notepadpp.nsi: the installer of Notepad++ for PiXPSP1 (build.sh of ../../notepadpp makes the directory)
!define APP "Notepad++"
!define VER "7.9.2"
!define PUBLISHER "Notepad++ Team (PiXPSP1 port: pixpports)"
!define LICENSE "${SRC}/license.txt"
!define MUI_ICON "${NPP}/PowerEditor/installer/images/npp_inst.ico"
!define MUI_UNICON "${NPP}/PowerEditor/installer/images/npp_inst.ico"
!define MUI_WELCOMEFINISHPAGE_BITMAP "${NPP}/PowerEditor/installer/images/wizard.bmp"
!define MUI_HEADERIMAGE
!define MUI_HEADERIMAGE_BITMAP "${NPP}/PowerEditor/installer/images/headerLeft.bmp"
!define MUI_FINISHPAGE_RUN "$INSTDIR\notepad++.exe"
!include pixp.nsh

; a running Notepad++ keeps its files open: its own mutex says so
!macro CHECKRUN UN
Function ${UN}checkRunning
again:
    System::Call 'kernel32::OpenMutex(i 0x100000, i 0, t "nppInstance") p .r0'
    IntPtrCmp $0 0 free
    System::Call 'kernel32::CloseHandle(p r0)'
    MessageBox MB_RETRYCANCEL|MB_ICONEXCLAMATION "Notepad++ is running. Close it, then choose Retry." /SD IDCANCEL IDRETRY again
    SetErrorLevel 2
    Quit
free:
FunctionEnd
!macroend
!insertmacro CHECKRUN ""
!insertmacro CHECKRUN "un."
Function .onInit
    Call checkRunning
FunctionEnd
Function un.onInit
    Call un.checkRunning
FunctionEnd

Section "Notepad++" SecMain
    SectionIn RO
    SetShellVarContext all
    SetOutPath "$INSTDIR"
    File "${SRC}/notepad++.exe"
    File "${SRC}/SciLexer.dll"
    File "${SRC}/langs.model.xml"
    File "${SRC}/stylers.model.xml"
    File "${SRC}/contextMenu.xml"
    File "${SRC}/change.log"
    File "${SRC}/readme.txt"
    File "${SRC}/license.txt"
    File "${SRC}/README.PIXP.md"
    SetOutPath "$INSTDIR\licenses"
    File "${SRC}/licenses/*.txt"
    SetOutPath "$INSTDIR"
    SetOverwrite off
    File "${SRC}/shortcuts.xml"
    SetOverwrite on
    CreateDirectory "$INSTDIR\plugins"
    SetOutPath "$INSTDIR\autoCompletion"
    File "${SRC}/autoCompletion/*.xml"
    SetOutPath "$INSTDIR\functionList"
    File "${SRC}/functionList/*.xml"
    SetOutPath "$INSTDIR\userDefineLangs"
    File "${SRC}/userDefineLangs/*.xml"
    SetOutPath "$INSTDIR\localization"
    File "${SRC}/localization/english.xml"
    SetOutPath "$INSTDIR"
    CreateShortCut "$SMPROGRAMS\Notepad++.lnk" "$INSTDIR\notepad++.exe"
    WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\App Paths\notepad++.exe" "" "$INSTDIR\notepad++.exe"
    WriteRegStr HKLM "Software\Notepad++" "" "$INSTDIR"
    !insertmacro PIXP_REGISTER "notepad++.exe"
SectionEnd
Section "Translations" SecLang
    SetOutPath "$INSTDIR\localization"
    File "${SRC}/localization/*.xml"
SectionEnd
Section "Themes" SecThemes
    SetOutPath "$INSTDIR\themes"
    File "${SRC}/themes/*.xml"
SectionEnd
Section "Entry in file menus" SecMenu
    WriteRegStr HKLM "Software\Classes\*\shell\Notepad++" "" "Edit with &Notepad++"
    WriteRegStr HKLM "Software\Classes\*\shell\Notepad++\command" "" '"$INSTDIR\notepad++.exe" "%1"'
SectionEnd
Section /o "Shortcut on the desktop" SecDesk
    SetShellVarContext all
    SetOutPath "$INSTDIR"
    CreateShortCut "$DESKTOP\Notepad++.lnk" "$INSTDIR\notepad++.exe"
SectionEnd
!insertmacro MUI_FUNCTION_DESCRIPTION_BEGIN
!insertmacro MUI_DESCRIPTION_TEXT ${SecMain} "The editor, with auto-completion and function lists."
!insertmacro MUI_DESCRIPTION_TEXT ${SecLang} "The menus and dialogs in other languages."
!insertmacro MUI_DESCRIPTION_TEXT ${SecThemes} "Colour themes."
!insertmacro MUI_DESCRIPTION_TEXT ${SecMenu} "Opens any file from its right-click menu."
!insertmacro MUI_DESCRIPTION_TEXT ${SecDesk} "An icon on the desktop of every user."
!insertmacro MUI_FUNCTION_DESCRIPTION_END

; (only what the installer put there: plug-ins of the user's stay, and so do the settings in Application Data)
Section "Uninstall"
    SetShellVarContext all
    Delete "$SMPROGRAMS\Notepad++.lnk"
    Delete "$DESKTOP\Notepad++.lnk"
    Delete "$INSTDIR\notepad++.exe"
    Delete "$INSTDIR\SciLexer.dll"
    Delete "$INSTDIR\langs.model.xml"
    Delete "$INSTDIR\stylers.model.xml"
    Delete "$INSTDIR\contextMenu.xml"
    Delete "$INSTDIR\shortcuts.xml"
    Delete "$INSTDIR\change.log"
    Delete "$INSTDIR\readme.txt"
    Delete "$INSTDIR\license.txt"
    Delete "$INSTDIR\README.PIXP.md"
    Delete "$INSTDIR\uninstall.exe"
    Delete "$INSTDIR\autoCompletion\*.xml"
    Delete "$INSTDIR\functionList\*.xml"
    Delete "$INSTDIR\userDefineLangs\*.xml"
    Delete "$INSTDIR\localization\*.xml"
    Delete "$INSTDIR\themes\*.xml"
    RMDir "$INSTDIR\autoCompletion"
    RMDir "$INSTDIR\functionList"
    RMDir "$INSTDIR\userDefineLangs"
    RMDir "$INSTDIR\localization"
    RMDir "$INSTDIR\themes"
    Delete "$INSTDIR\licenses\*.txt"
    RMDir "$INSTDIR\licenses"
    RMDir "$INSTDIR\plugins"
    RMDir "$INSTDIR"
    DeleteRegKey HKLM "Software\Classes\*\shell\Notepad++"
    DeleteRegKey HKLM "Software\Microsoft\Windows\CurrentVersion\App Paths\notepad++.exe"
    DeleteRegKey HKLM "Software\Notepad++"
    DeleteRegKey HKLM "${UNKEY}"
SectionEnd
