; pixp.nsh: what the installers of the ports have in common. makensis is given PORT (arm32, arm64), SRC (the program's
; directory) and OUT (the installer). The script defines APP, VER, PUBLISHER and, to taste, LICENSE, before it.
Unicode true
!if ${PORT} == arm64
Target arm64-unicode
!define PORTNAME "ARM64"
!else
Target arm-unicode
!define PORTNAME "32-bit ARM"
!endif
SetCompressor /SOLID lzma
SetCompressorDictSize 32
ManifestSupportedOS none
RequestExecutionLevel admin
Name "${APP} ${VER}"
OutFile "${OUT}"
InstallDir "$PROGRAMFILES\${APP}"
!define UNKEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\${APP}"
InstallDirRegKey HKLM "${UNKEY}" "InstallLocation"
BrandingText "${APP} ${VER} for PiXPSP1 (${PORTNAME})"
ShowInstDetails nevershow
!include MUI2.nsh
!include FileFunc.nsh
!define MUI_ABORTWARNING
!define MUI_FINISHPAGE_NOAUTOCLOSE
!insertmacro MUI_PAGE_WELCOME
!ifdef LICENSE
!insertmacro MUI_PAGE_LICENSE "${LICENSE}"
!endif
!insertmacro MUI_PAGE_COMPONENTS
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "English"

; the uninstaller, and the line in Add or Remove Programs (last in the main section)
!macro PIXP_REGISTER EXE
    WriteUninstaller "$INSTDIR\uninstall.exe"
    WriteRegStr HKLM "${UNKEY}" "DisplayName" "${APP} ${VER}"
    WriteRegStr HKLM "${UNKEY}" "DisplayVersion" "${VER}"
    WriteRegStr HKLM "${UNKEY}" "DisplayIcon" "$INSTDIR\${EXE}"
    WriteRegStr HKLM "${UNKEY}" "Publisher" "${PUBLISHER}"
    WriteRegStr HKLM "${UNKEY}" "InstallLocation" "$INSTDIR"
    WriteRegStr HKLM "${UNKEY}" "UninstallString" '"$INSTDIR\uninstall.exe"'
    WriteRegStr HKLM "${UNKEY}" "QuietUninstallString" '"$INSTDIR\uninstall.exe" /S'
    WriteRegDWORD HKLM "${UNKEY}" "NoModify" 1
    WriteRegDWORD HKLM "${UNKEY}" "NoRepair" 1
    SectionGetSize ${SecMain} $0
    WriteRegDWORD HKLM "${UNKEY}" "EstimatedSize" $0
!macroend
