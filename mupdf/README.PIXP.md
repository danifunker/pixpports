# MuPDF for PiXPSP1

MuPDF 1.28.7 for both ports of PiXPSP1 (Windows XP SP1 on the Raspberry Pi), 32-bit ARM and ARM64: `mupdf.exe`, a small viewer of
PDF (XPS, CBZ and images too), and `mutool.exe`, which converts, takes apart and repairs PDF files on the command line. An
unofficial build, not from Artifex. Licence: GNU Affero GPL 3 (`COPYING.txt`), and those in `licenses/`.

Keys of the viewer: Page Up and Down, `+` and `-`, `W` and `H` (fit the width, the height), `/` (search), `L` and `R` (turn), `F`
(full screen), `F1` (all of them). There is no menu and no printing: that is how MuPDF's own viewer is.

Left out: EPUB and HTML, `mutool run` (scripts), and the fonts for Chinese, Japanese and Korean beyond the common ones.

## Building

    ./build.sh                  # both ports: out/<port>/MuPDF
    ../nsis/make-installers.sh  # the installers

It needs what [`../curl`](../curl/README.PIXP.md) needs. The source is fetched once and checked.

## Changes

`patches/01-windows-xp.diff`: no `SetDefaultDllDirectories` (XP has not got it), and no assembly for 32-bit ARM, which is for
Linux. `src/main.c` starts the viewer; `src/xpfix.h` has a few definitions.

## Runs

In QEMU on both ports (2027-01-01), not on a real board: a PDF file opened in the viewer, pages drawn with `mutool` (on ARM64 also those of a 36-page
document, which look as Poppler draws them), and damaged files, which are refused or drawn in part. On ARM64 the installer, and
a PDF file opened from Windows. Not tried: XPS, CBZ, forms, signatures.
