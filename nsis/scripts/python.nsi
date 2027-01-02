; python.nsi: the installer of Python for PiXPSP1 (build.sh of ../../python makes the directory; FILES is the list for the
; uninstaller, from make-installers.sh). Packages that pip installed are the user's: they stay.
!define APP "Python 3.9"
!define VER "3.9.25"
!define PUBLISHER "Python Software Foundation (PiXPSP1 port: pixpports)"
!define LICENSE "${SRC}/LICENSE.txt"
!include pixp.nsh
!define CORE "Software\Python\PythonCore\3.9"

Function .onInit
    StrCpy $0 $WINDIR 2     ; (the drive of Windows: on ARM64 C: is a small one to start from)
    StrCpy $INSTDIR "$0\Python39"
    ReadRegStr $0 HKLM "${UNKEY}" "InstallLocation"
    StrCmp $0 "" +2
    StrCpy $INSTDIR $0
FunctionEnd
Section "Python" SecMain
    SectionIn RO
    SetShellVarContext all
    SetOutPath "$INSTDIR"
    File /r /x __pycache__ "${SRC}/*"
    CreateDirectory "$SMPROGRAMS\Python 3.9"
    CreateShortCut "$SMPROGRAMS\Python 3.9\Python 3.9.lnk" "$INSTDIR\python.exe"
    CreateShortCut "$SMPROGRAMS\Python 3.9\Read me.lnk" "$INSTDIR\README.PIXP.md"
    WriteRegStr HKLM "${CORE}" "DisplayName" "Python 3.9"
    WriteRegStr HKLM "${CORE}" "Version" "${VER}"
    WriteRegStr HKLM "${CORE}\InstallPath" "" "$INSTDIR\"
    WriteRegStr HKLM "${CORE}\InstallPath" "ExecutablePath" "$INSTDIR\python.exe"
    WriteRegStr HKLM "${CORE}\InstallPath" "WindowedExecutablePath" "$INSTDIR\pythonw.exe"
    WriteRegStr HKLM "${CORE}\PythonPath" "" "$INSTDIR\Lib\;$INSTDIR\DLLs\"
    !insertmacro PIXP_REGISTER "python.exe"
SectionEnd
Section "Open .py files with Python" SecPy
    WriteRegStr HKLM "Software\Classes\.py" "" "Python.File"
    WriteRegStr HKLM "Software\Classes\.pyw" "" "Python.NoConFile"
    WriteRegStr HKLM "Software\Classes\Python.File" "" "Python File"
    WriteRegStr HKLM "Software\Classes\Python.File\DefaultIcon" "" "$INSTDIR\python.exe,0"
    WriteRegStr HKLM "Software\Classes\Python.File\shell\open\command" "" '"$INSTDIR\python.exe" "%1" %*'
    WriteRegStr HKLM "Software\Classes\Python.NoConFile" "" "Python File (no console)"
    WriteRegStr HKLM "Software\Classes\Python.NoConFile\DefaultIcon" "" "$INSTDIR\pythonw.exe,0"
    WriteRegStr HKLM "Software\Classes\Python.NoConFile\shell\open\command" "" '"$INSTDIR\pythonw.exe" "%1" %*'
    System::Call 'shell32::SHChangeNotify(i 0x08000000, i 0, p 0, p 0)'
SectionEnd
Section /o "pip, to install packages" SecPip
    nsExec::ExecToLog '"$INSTDIR\python.exe" -E -s -m ensurepip --default-pip'
    Pop $0
SectionEnd
!insertmacro MUI_FUNCTION_DESCRIPTION_BEGIN
!insertmacro MUI_DESCRIPTION_TEXT ${SecMain} "The interpreter and its library."
!insertmacro MUI_DESCRIPTION_TEXT ${SecPy} "A double click on a .py file runs it."
!insertmacro MUI_DESCRIPTION_TEXT ${SecPip} "pip and setuptools; takes some minutes. Use it as: python -m pip"
!insertmacro MUI_FUNCTION_DESCRIPTION_END

Section "Uninstall"
    SetShellVarContext all
    Delete "$SMPROGRAMS\Python 3.9\*.lnk"
    RMDir "$SMPROGRAMS\Python 3.9"
    !include "${FILES}"
    Delete "$INSTDIR\uninstall.exe"
    RMDir "$INSTDIR"
    ReadRegStr $0 HKLM "Software\Classes\Python.File\DefaultIcon" ""
    StrCmp $0 "$INSTDIR\python.exe,0" 0 other
    DeleteRegKey HKLM "Software\Classes\Python.File"
    DeleteRegKey HKLM "Software\Classes\Python.NoConFile"
    DeleteRegValue HKLM "Software\Classes\.py" ""
    DeleteRegValue HKLM "Software\Classes\.pyw" ""
    DeleteRegKey /ifempty HKLM "Software\Classes\.py"
    DeleteRegKey /ifempty HKLM "Software\Classes\.pyw"
    System::Call 'shell32::SHChangeNotify(i 0x08000000, i 0, p 0, p 0)'
other:
    DeleteRegKey HKLM "${CORE}"
    DeleteRegKey HKLM "${UNKEY}"
SectionEnd
