# WinDirStat for PiXPSP1

WinDirStat 1.1.2 for both ports of PiXPSP1 (Windows XP SP1 on the Raspberry Pi), 32-bit ARM and ARM64: shows what fills a disk, as a tree, a
list of file types and a map. An unofficial build, not from the WinDirStat project. Licence: GNU GPL 2.

English, Czech, German, Spanish, French, Hungarian, Italian, Polish and Russian. Not here: Bulgarian, whose source is not in the release, and the
help files.

## Building

    ./build.sh                  # both ports: out/<port>/WinDirStat

It needs the applications kit of PiXPSP1 (`tools/apps64`), with its MFC 4.2. `../nsis/make-installers.sh` makes the installer.

## Changes

`patches/01-windirstat-mfc42-arm.diff`: the source for MFC 7 made to fit MFC 4.2, pointers kept whole on 64 bits, and a manifest for any processor.
`src/atlbase.h` and `src/wds.h` have the few classes of a later ATL that it uses.

## Runs

In QEMU on both ports (2027-01-02), not on a real board: the choice of drives, a scan of the Windows drive, the map, the About window.
Not tried: the clean-ups, the settings, the other languages.
