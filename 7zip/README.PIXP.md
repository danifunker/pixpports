# 7-Zip for PiXPSP1

7-Zip 26.07 of Igor Pavlov, for both ports of PiXPSP1 (Windows XP SP1 on the Raspberry Pi): 32-bit ARM and ARM64. An
unofficial build, not from 7-zip.org, whose own ARM builds need a later Windows. Licence: GNU LGPL, with the unRAR
restriction for the RAR code and BSD licences for some files (`License.txt`).

It has the whole of 7-Zip: the file manager (`7zFM.exe`), the dialogs (`7zG.exe`), the command line (`7z.exe`), all
formats (`7z.dll`), the menu of Explorer (`7-zip.dll`), and the modules of self-extracting archives for the port it is
built for (`7z.sfx`, `7zCon.sfx`).

## Installing

Start `7z2607-pixpsp1-<port>.exe`; `/S` installs without questions, `/D="C:\directory"` elsewhere. It is 7-Zip's own
installer, and the program is removed in Add or Remove Programs.

## Building

    ./build.sh                  # both ports
    ./build.sh arm64            # one

It needs the SDK of PiXPSP1 (`build/make-xpsdk.sh` there), and `7z` and, for ARM64, clang (the image `pixp-clang`) on
the machine that builds. The source comes from 7-zip.org's releases, checked by its SHA-256; the help and the
translations, which are not in the source, from the release for ARM64.

## Changes

The source is as released but for `patches/01-no-delayload.diff` (mpr.dll is loaded with the program: the SDK has no
helper for loading it late). The build sets XP as the oldest Windows (`Z7_WIN32_WINNT_MIN`; 7-Zip has Vista for ARM),
so that newer functions are looked up when it runs. `src/` has what the SDK lacks: three interface ids, an atomic
addition for ARM64, and the compiler's array copy for 32-bit ARM.

## Runs

In QEMU on both ports (2027-01-01), not on a real board:

- the installer, in its window and with `/S`, and the uninstaller, which leaves nothing
- archives of a PC tested: 7z (LZMA2, PPMd, encrypted), zip (Deflate64, LZMA with AES), tar.gz, bz2, xz, zst, ISO, and 36
  RAR archives, whose files are stored: RAR's own compression is not tried
- 7z, zip, tar, wim and xz made there and tested on the PC; a self-extracting archive made and run there
- the file manager inside an archive, the menu of Explorer, and the benchmark
