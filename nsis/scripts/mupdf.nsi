; mupdf.nsi: the installer of MuPDF for PiXPSP1 (build.sh of ../../mupdf makes the directory)
!define APP "MuPDF"
!define VER "1.28.7"
!define PUBLISHER "Artifex Software (PiXPSP1 port: pixpports)"
!define LICENSE "${SRC}/COPYING.txt"
!define MUI_FINISHPAGE_RUN "$INSTDIR\mupdf.exe"
!include pixp.nsh

Section "MuPDF" SecMain
    SectionIn RO
    SetShellVarContext all
    SetOutPath "$INSTDIR"
    File "${SRC}/mupdf.exe"
    File "${SRC}/mutool.exe"
    File "${SRC}/COPYING.txt"
    File "${SRC}/README.PIXP.md"
    SetOutPath "$INSTDIR\licenses"
    File "${SRC}/licenses/*.txt"
    SetOutPath "$INSTDIR"
    CreateShortCut "$SMPROGRAMS\MuPDF.lnk" "$INSTDIR\mupdf.exe"
    WriteRegStr HKLM "Software\Classes\Applications\mupdf.exe\shell\open\command" "" '"$INSTDIR\mupdf.exe" "%1"'
    !insertmacro PIXP_REGISTER "mupdf.exe"
SectionEnd
Section "Open PDF files with MuPDF" SecPdf
    ReadRegStr $0 HKLM "Software\Classes\.pdf" ""
    StrCmp $0 "MuPDF.Document" +2
    WriteRegStr HKLM "${UNKEY}" "PreviousPdf" "$0"
    WriteRegStr HKLM "Software\Classes\.pdf" "" "MuPDF.Document"
    WriteRegStr HKLM "Software\Classes\.pdf" "Content Type" "application/pdf"
    WriteRegStr HKLM "Software\Classes\MuPDF.Document" "" "PDF document"
    WriteRegStr HKLM "Software\Classes\MuPDF.Document\DefaultIcon" "" "$INSTDIR\mupdf.exe,0"
    WriteRegStr HKLM "Software\Classes\MuPDF.Document\shell\open\command" "" '"$INSTDIR\mupdf.exe" "%1"'
    System::Call 'shell32::SHChangeNotify(i 0x08000000, i 0, p 0, p 0)'
SectionEnd
Section /o "Shortcut on the desktop" SecDesk
    SetShellVarContext all
    CreateShortCut "$DESKTOP\MuPDF.lnk" "$INSTDIR\mupdf.exe"
SectionEnd
!insertmacro MUI_FUNCTION_DESCRIPTION_BEGIN
!insertmacro MUI_DESCRIPTION_TEXT ${SecMain} "The viewer, and mutool for the command line."
!insertmacro MUI_DESCRIPTION_TEXT ${SecPdf} "A double click on a PDF file opens it in MuPDF."
!insertmacro MUI_DESCRIPTION_TEXT ${SecDesk} "An icon on the desktop of every user."
!insertmacro MUI_FUNCTION_DESCRIPTION_END

Section "Uninstall"
    SetShellVarContext all
    Delete "$SMPROGRAMS\MuPDF.lnk"
    Delete "$DESKTOP\MuPDF.lnk"
    Delete "$INSTDIR\mupdf.exe"
    Delete "$INSTDIR\mutool.exe"
    Delete "$INSTDIR\COPYING.txt"
    Delete "$INSTDIR\README.PIXP.md"
    Delete "$INSTDIR\licenses\*.txt"
    Delete "$INSTDIR\uninstall.exe"
    RMDir "$INSTDIR\licenses"
    RMDir "$INSTDIR"
    ; (what opened PDF files before gets them back, unless the user has chosen another since)
    ReadRegStr $0 HKLM "Software\Classes\.pdf" ""
    StrCmp $0 "MuPDF.Document" 0 other
    ReadRegStr $1 HKLM "${UNKEY}" "PreviousPdf"
    StrCmp $1 "" 0 +3
    DeleteRegKey HKLM "Software\Classes\.pdf"
    Goto other
    WriteRegStr HKLM "Software\Classes\.pdf" "" "$1"
other:
    DeleteRegKey HKLM "Software\Classes\MuPDF.Document"
    DeleteRegKey HKLM "Software\Classes\Applications\mupdf.exe"
    DeleteRegKey HKLM "${UNKEY}"
    System::Call 'shell32::SHChangeNotify(i 0x08000000, i 0, p 0, p 0)'
SectionEnd
