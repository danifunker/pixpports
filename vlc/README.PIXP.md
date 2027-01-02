# VLC for PiXPSP1

VLC media player 3.0.22 for both ports of PiXPSP1 (Windows XP SP1 on the Raspberry Pi), 32-bit ARM and ARM64. An unofficial build, not from
VideoLAN; please do not report its faults to them. Licence: GPL 2 or later (`COPYING.txt`), and those in `licenses/`.

**The window is not VLC's own.** That one needs Qt, which has no version for Windows XP on ARM. In its place is a small one of Windows' own
controls: menus, the picture, time, play, stop, jump, volume, tracks, subtitles, aspect ratio, playlist, files dropped on it. There is
no window for the settings: they are in `Application Data\vlc\vlcrc`, or given on the command line (`vlc.exe --help` writes `vlc-help.txt`).
VLC's keys work: space, F for the full screen, Alt and the arrows to jump, Ctrl and up or down for the volume.

It plays what VLC's FFmpeg 4.4.5 reads: H.264, HEVC, MPEG-1, 2 and 4, VP8, VP9, Theora, WMV, MJPEG; AAC, MP3, AC-3, DTS, FLAC, Vorbis, Opus, WMA; in MP4,
MKV, AVI, TS, MOV, WMV, OGG, FLV and more. 203 of VLC's plugins are here.

Left out:

- AV1 (its decoder is a library of its own), and DVD menus, Blu-ray and audio CDs,
- streams over https: no TLS yet; http, mms, udp and rtp go,
- the web and Lua interfaces, skins, Chromecast,
- help by the graphics chip: everything is decoded by the processor and drawn by DirectDraw.

The first start opens every plugin and takes long. The installer makes a list of them (`plugins\plugins.dat`) and later starts are
faster; from the zip, do it once by `vlc.exe -I dummy --dummy-quiet --reset-plugins-cache vlc://quit`.

## Building

    ../curl/build.sh                        # once, for zlib
    ./build.sh                              # FFmpeg (ffmpeg.sh) and VLC, both ports: out/<port>/VLC
    ../nsis/make-installers.sh              # the installers

It needs what [`../curl`](../curl/README.PIXP.md) needs. The sources are fetched once and checked.

## Changes

- `patches/vlc-01-windows-xp-arm.diff`: three small ones: no touch screens, no taskbar buttons of Windows 7, a type the headers here have.
- `src/winui.c`: the window, as a plugin of VLC.
- `src/main.c`: `vlc.exe`, after VLC's own, without what Windows XP has not.
- `src/xpvlc.c`, `src/iconv.c`, `config.h`, `plugins.py`: functions of newer Windows, character sets by Windows' code pages, what is built.

## Runs

In QEMU on both ports (2027-01-01), not on a real board: H.264 with AAC and a subtitle file, and Motion JPEG with MP3, at full speed; playlist, full
screen, snapshot, menus, keys; the installer and uninstaller. On ARM64 also VP8 with Vorbis, and sound written to a file (nobody listened to it).
Not tried: network streams, most formats, and what a real Raspberry Pi can keep up with.
