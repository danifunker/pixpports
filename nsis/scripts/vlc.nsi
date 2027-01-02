; vlc.nsi: the installer of VLC for PiXPSP1 (build.sh of ../../vlc makes the directory)
!define APP "VLC media player"
!define VER "3.0.22"
!define PUBLISHER "VideoLAN (PiXPSP1 port: pixpports)"
!define LICENSE "${SRC}/COPYING.txt"
!define MUI_FINISHPAGE_RUN "$INSTDIR\vlc.exe"
!include pixp.nsh

; each ending the files of which can be opened with VLC
!macro KINDS DO
    !insertmacro ${DO} 3gp
    !insertmacro ${DO} aac
    !insertmacro ${DO} ac3
    !insertmacro ${DO} avi
    !insertmacro ${DO} flac
    !insertmacro ${DO} flv
    !insertmacro ${DO} m2ts
    !insertmacro ${DO} m4a
    !insertmacro ${DO} m4v
    !insertmacro ${DO} mka
    !insertmacro ${DO} mkv
    !insertmacro ${DO} mov
    !insertmacro ${DO} mp3
    !insertmacro ${DO} mp4
    !insertmacro ${DO} mpeg
    !insertmacro ${DO} mpg
    !insertmacro ${DO} ogg
    !insertmacro ${DO} ogv
    !insertmacro ${DO} opus
    !insertmacro ${DO} ts
    !insertmacro ${DO} vob
    !insertmacro ${DO} wav
    !insertmacro ${DO} webm
    !insertmacro ${DO} wma
    !insertmacro ${DO} wmv
!macroend
!macro WITH EXT
    WriteRegStr HKLM "Software\Classes\.${EXT}\OpenWithList\vlc.exe" "" ""
!macroend
; (what the ending had before is kept in VLC.backup, and put back by the uninstaller)
!macro TAKE EXT
    ReadRegStr $0 HKLM "Software\Classes\.${EXT}" ""
    StrCmp $0 "VLC.media" +3
    WriteRegStr HKLM "Software\Classes\.${EXT}" "VLC.backup" "$0"
    WriteRegStr HKLM "Software\Classes\.${EXT}" "" "VLC.media"
!macroend
!macro GIVEBACK EXT
    DeleteRegKey HKLM "Software\Classes\.${EXT}\OpenWithList\vlc.exe"
    DeleteRegKey /ifempty HKLM "Software\Classes\.${EXT}\OpenWithList"
    ReadRegStr $0 HKLM "Software\Classes\.${EXT}" ""
    StrCmp $0 "VLC.media" 0 +3
    ReadRegStr $0 HKLM "Software\Classes\.${EXT}" "VLC.backup"
    WriteRegStr HKLM "Software\Classes\.${EXT}" "" "$0"
    DeleteRegValue HKLM "Software\Classes\.${EXT}" "VLC.backup"
!macroend

Section "VLC media player" SecMain
    SectionIn RO
    SetShellVarContext all
    SetOutPath "$INSTDIR"
    File "${SRC}/vlc.exe"
    File "${SRC}/libvlc.dll"
    File "${SRC}/libvlccore.dll"
    File "${SRC}/*.txt"
    File "${SRC}/README.PIXP.md"
    ; (an older version's plugins do not belong to this one)
    RMDir /r "$INSTDIR\plugins"
    File /r "${SRC}/plugins"
    SetOutPath "$INSTDIR\licenses"
    File "${SRC}/licenses/*.txt"
    SetOutPath "$INSTDIR"
    CreateShortCut "$SMPROGRAMS\VLC media player.lnk" "$INSTDIR\vlc.exe"
    WriteRegStr HKLM "Software\Classes\Applications\vlc.exe\shell\open\command" "" '"$INSTDIR\vlc.exe" "%1"'
    WriteRegStr HKLM "Software\Classes\Applications\vlc.exe" "FriendlyAppName" "VLC media player"
    !insertmacro KINDS WITH
    ; the list of plugins, so that VLC need not open each one at every start
    DetailPrint "Making the list of plugins..."
    nsExec::Exec '"$INSTDIR\vlc.exe" -I dummy --dummy-quiet --ignore-config --reset-plugins-cache vlc://quit'
    Pop $0
    !insertmacro PIXP_REGISTER "vlc.exe"
SectionEnd
Section /o "Shortcut on the desktop" SecDesk
    SetShellVarContext all
    CreateShortCut "$DESKTOP\VLC media player.lnk" "$INSTDIR\vlc.exe"
SectionEnd
Section /o "Open video and sound files with VLC" SecOpen
    WriteRegStr HKLM "Software\Classes\VLC.media" "" "Media file"
    WriteRegStr HKLM "Software\Classes\VLC.media\DefaultIcon" "" "$INSTDIR\vlc.exe,0"
    WriteRegStr HKLM "Software\Classes\VLC.media\shell\open\command" "" '"$INSTDIR\vlc.exe" "%1"'
    !insertmacro KINDS TAKE
    System::Call 'shell32::SHChangeNotify(i 0x08000000, i 0, p 0, p 0)'
SectionEnd
!insertmacro MUI_FUNCTION_DESCRIPTION_BEGIN
!insertmacro MUI_DESCRIPTION_TEXT ${SecMain} "The player and its plugins."
!insertmacro MUI_DESCRIPTION_TEXT ${SecDesk} "An icon on the desktop of every user."
!insertmacro MUI_DESCRIPTION_TEXT ${SecOpen} "A double click on a media file opens it in VLC, not in Windows Media Player. Without this, VLC is in Open With."
!insertmacro MUI_FUNCTION_DESCRIPTION_END

; (the settings, in Application Data\vlc of each user, stay)
Section "Uninstall"
    SetShellVarContext all
    Delete "$SMPROGRAMS\VLC media player.lnk"
    Delete "$DESKTOP\VLC media player.lnk"
    Delete "$INSTDIR\vlc.exe"
    Delete "$INSTDIR\libvlc.dll"
    Delete "$INSTDIR\libvlccore.dll"
    Delete "$INSTDIR\AUTHORS.txt"
    Delete "$INSTDIR\COPYING.txt"
    Delete "$INSTDIR\README.PIXP.md"
    Delete "$INSTDIR\licenses\*.txt"
    Delete "$INSTDIR\uninstall.exe"
    RMDir /r "$INSTDIR\plugins"
    RMDir "$INSTDIR\licenses"
    RMDir "$INSTDIR"
    !insertmacro KINDS GIVEBACK
    DeleteRegKey HKLM "Software\Classes\VLC.media"
    DeleteRegKey HKLM "Software\Classes\Applications\vlc.exe"
    System::Call 'shell32::SHChangeNotify(i 0x08000000, i 0, p 0, p 0)'
    DeleteRegKey HKLM "${UNKEY}"
SectionEnd
