# frhed for PiXPSP1

frhed 1.0.25, the free hex editor, for both ports of PiXPSP1 (Windows XP SP1 on the Raspberry Pi), 32-bit ARM and ARM64: shows and edits the
bytes of a file. An unofficial build, not from the frhed project. Licence: GNU GPL 2 or later.

It is the [line of frhed](https://github.com/datadiode/frhed) that Jochen Neubeck keeps, here at commit bf51beb5, in English alone.
`hekseditU.dll` is the editor itself, which other programs can use.

## Building

    ./build.sh                  # both ports: out/<port>/frhed

It needs the SDK in PiXPSP1's build trees and a container with Microsoft C; see `../common/ms.sh`. `../nsis/make-installers.sh` makes the installer.

## Changes

`patches/01-frhed-arm.diff` (the version in what it copies as rich text), `src/compat.cpp` (functions that XP has by number alone).

## Runs

In QEMU on both ports (2027-01-02), not on a real board: a file opened, bytes changed and saved, the Find window.
Not tried: templates, bit manipulation, disks opened as such, printing.
