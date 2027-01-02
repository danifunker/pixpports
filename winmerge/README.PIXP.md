# WinMerge for PiXPSP1

WinMerge 2011 for both ports of PiXPSP1 (Windows XP SP1 on the Raspberry Pi), 32-bit ARM and ARM64: compares and merges files and folders. An
unofficial build, not from the WinMerge project. Licence: GNU GPL 2 or later.

It is the [line of WinMerge](https://github.com/datadiode/winmerge2011) that Jochen Neubeck keeps working on Windows XP, without MFC; here at commit
f208a78d. Not here: the extension of Explorer's menu, the plug-ins, and the transformations that need other programs.

## Building

    ./build.sh                  # both ports: out/<port>/WinMerge

It needs the SDK in PiXPSP1's build trees and a container with Microsoft C; see `../common/ms.sh`. `../nsis/make-installers.sh` makes the installer.

## Changes

| What | Why |
|---|---|
| `patches/01-winmerge-arm.diff` | the toolbar's pictures are scaled by our own code, in place of GDI+, which PiXPSP1 gives a program that asks in another way; EASTL is told of ARM64 |
| `src/compat.cpp` | that scaling, and the few functions of Windows that XP has by number alone |
| `src/MetaHost.h`, `src/wm.h` | declarations that are in no header for XP |

## Runs

In QEMU on both ports (2027-01-02), not on a real board: two files compared, a difference copied across and saved, two folders compared.
Not tried: the settings, filters, reports, archives, the other languages.
