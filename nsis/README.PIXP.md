# NSIS for PiXPSP1

The Nullsoft Scriptable Install System 3.12 making installers for both ports of PiXPSP1. `makensis` runs on the Linux
machine that builds; the installers run on the port. Licence: zlib/libpng, and the Common Public License for the LZMA
module, with its exception for installers (NSIS's `COPYING`).

    ./build.sh                  # out/nsis: makensis, and the stubs and plug-ins of both ports
    ./make-installers.sh        # out/installers: Notepad++, DOSBox, MuPDF and legcon

A script of one's own starts with `Target arm64-unicode` or `Target arm-unicode`, or includes `scripts/pixp.nsh`, which
has the pages and the entry in Add or Remove Programs (`scripts/dosbox.nsi` is the short example):

    NSISDIR=$PWD/out/nsis NSISCONFDIR=$PWD/out/nsis out/nsis/makensis script.nsi

Plug-ins: System, nsDialogs, UserInfo, LangDLL, StartMenu, nsExec.

## Changes

| Patch | What |
|---|---|
| `01-arm.diff` | the target `arm-unicode`, and `System::Call` for both processors (NSIS had a dozen functions by name on ARM64, and nothing on 32-bit ARM). Callbacks are not there |
| `02-regdeletekeyex.diff` | `RegDeleteKeyEx` is looked up when it runs on ARM64 too: XP SP1 has not got it |
| `03-default-target.diff` | `makensis` starts with the ARM64 stub, for there is none for x86 |

## Runs

In QEMU on both ports (2027-01-01), not on a real board: every page of DOSBox's installer to the start of the program from
the last one, both installers with `/S`, and both uninstallers, which leave nothing. `System::Call`: Notepad++'s
installer asks the system with it whether the program is open, and then refuses (exit code 2 with `/S`). MuPDF's and legcon's: `/S` on both ports,
and their uninstallers on ARM64.

Every installer puts the licences of what is in the program in `licenses` (`../common/licenses.sh`).
