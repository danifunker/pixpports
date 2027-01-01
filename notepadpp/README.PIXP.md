# Notepad++ for PiXPSP1

Notepad++ 7.9.2 for both ports of PiXPSP1 (Windows XP SP1 on the Raspberry Pi): 32-bit ARM and ARM64. An unofficial
build, not from the Notepad++ team. Licence: GPL (`license.txt`). 7.9.2 is the last version of Notepad++ for Windows
XP; the later ones use functions XP does not have.

## Not in this build

- **The updater and the list of plug-ins** (Plugins Admin): both fetch programs for PCs.
- **Plug-ins**: one has to be built for the port; those on the net are for PCs and do not load.
- The menu of Explorer is a plain "Edit with Notepad++" entry, not Notepad++'s own extension, whose source is apart.

## Building

    ./build.sh                          # both ports: out/<port>/Notepad++
    ../nsis/build.sh                    # once: the installer maker
    ../nsis/make-installers.sh          # the installers

It needs the SDK of PiXPSP1 (`build/make-xpsdk.sh` there). The source (commit 0762af5, tag v7.9.2, with its Scintilla)
and Boost 1.70, for the regular expressions, are fetched once and checked.

## Changes

| What | Why |
|---|---|
| `patches/01-scilexer-hash.diff` | Notepad++ loads only a `SciLexer.dll` signed by its team. This one is built here, so the program knows it by its SHA-256, which the build puts in |
| `src/compat.cpp` | `std::mutex` on critical sections (the library's needs Vista), the clock, locale functions msvcrt.dll has not, and the wide strings its `localeconv` has not |
| `src/ilkgen.pl` | atomic operations for the processors of the Raspberry Pi 3 and 4 (from PiXPSP1's `tools/apps64`) |
| `src/manifest.rc` | the manifest, which Visual Studio puts in by itself |
| Boost's `is_function_cxx_11.hpp` | ARM has one calling convention: the others repeated it |

## Runs

In QEMU on both ports (2027-01-01), not on a real board: the installer (`/S`) and the uninstaller, a C++ file opened with
its colours and folding, a regular expression replaced throughout, and the file saved. Not tried: printing, macros, the
other languages and themes.
