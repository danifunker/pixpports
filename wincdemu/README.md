# WinCDEmu for PiXPSP1

WinCDEmu 4.1 (sysprogs/WinCDEmu, LGPL), the virtual CD/DVD drive for ISO, CUE, NRG, MDS, CCD and IMG images,
for both ports of PiXPSP1: ARM64 and 32-bit ARM. The sources are not copied here: the build takes them from
their repositories at fixed commits and applies the changes of this directory.

| File | |
|---|---|
| `patches/WinCDEmu.diff`, `BazisLib.diff`, `stlport-kernel.diff` | the changes to sysprogs' three repositories: ARM64 and ARM sections of the driver's INF, XP's ATL 3.0 in place of ATL 7, XP's SDK and DDK |
| `build-sys.sh` | the driver, `BazisVirtualCDBus.sys`, against the port's DDK |
| `build-app.sh` | the programs: the mounter, the Explorer menu extension, the autorun disabler, `wcdsetup.exe` |
| `wcdsetup.cpp` | `wcdsetup /install` and `/uninstall`: what WinCDEmu's own installer does (the root device of the driver, the COM registrations, the image file types); the installer's stub is not in WinCDEmu's source |
| `inc/` | declarations the builds need that XP's headers lack (`a64wcd.h`, `a64atl7.h`, MMC-5 structures) |
| `a64wcdk.c`, `strgen.pl`, `vcxfiles.pl` | small kernel routines XP's ksecdd and run-time lack; the string table and the source lists, made without the Windows-only tools of the original build |

## Building

It is built by PiXPSP1's app recipe, `apps/wincdemu.sh` there, with that project's kit for outside programs
(`tools/apps64`):

    build/get-apps.sh arm64 wincdemu      # ARM64: vmnt64.exe, batchmnt64.exe, arm64\...
    build/get-apps.sh arm32 wincdemu      # 32-bit ARM: vmnt.exe, batchmnt.exe, arm\...

The recipe clones sysprogs/WinCDEmu at 07e0924, BazisLib at 7363a16 and STLport-kernel at a0ad014, fetches
WTL 8.0 (SHA-256 checked) and this repository, applies `patches/*.diff` and runs the two build scripts.

## On the target

- The virtual drives are CD-ROM class devices: the system needs `cdrom.sys` (and `redbook.sys`, which
  `cdrom.inf` installs with it). PiXPSP1 builds both since 2026-12-17; cards older than that have neither.
- XP's `cdrom.inf` asks for `imapi.sys`, the CD burning filter, which exists for x86 only. PiXPSP1's
  `cdrom.inf` leaves it out on ARM.
- The driver is signed with the developer test key of PiXPSP1 (`sdk/driversign` there) when a card is built.
- `install.cmd` on the card runs `wcdsetup /install`.

## State

2026-12-17: `wcdsetup /install` ran on an emulated ARM64 system (exit code 0, the bus driver installed), and a
mount brought up "Found New Hardware: WinCDEmu drive". A mounted image appearing as a drive letter has not
been seen in the emulator yet. On hardware (Raspberry Pi 4, ARM64) the drivers were being tried the same day.
The 32-bit ARM build compiles; it has not been run.
