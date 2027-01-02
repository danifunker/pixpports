# Aura for PiXPSP1

Aura 0.10.0, a web browser with an engine of its own, for both ports of PiXPSP1 (Windows XP SP1 on the Raspberry Pi), 32-bit ARM
and ARM64. It was written for Mac OS 9 by Nathan Ollerenshaw; this is the Windows version of
[GenSayer's fork](https://github.com/GenSayer/aura) (branch `win32`, commit `25b7eb7`). An unofficial build. Licence: MIT
(`COPYING.txt`), and those in `licenses/`.

**Nobody has reviewed Aura for security; its authors say so themselves.** Do not use it for a bank or anything else that matters.

It speaks TLS 1.2 and 1.3 by itself, with its own list of certificate authorities, so it does not depend on what Windows XP
can do. Pages that need what it has not (WebAssembly, WebGL, video) do not work, and heavy pages are slow. Bookmarks, history
and cookies are in `Application Data\Aura` of each user, and stay when Aura is uninstalled. To make it the default browser:
Preferences.

## Building

    ./build.sh                  # both ports: out/<port>/Aura
    ../nsis/make-installers.sh  # the installers

It needs what [`../curl`](../curl/README.PIXP.md) needs, and gcc for a tool that runs on the PC. The source is fetched once.

## Changes

None in Aura's own source. `src/` has what its compiler and libraries lack for Windows XP on ARM: definitions (`xpfix.h`,
`windows.h`), and a start as a Windows program (`main.c`); the functions of C99 are in `crt/xp` of ruststdwinnt4. `embed.py` does the work of `#embed`.

## Tests

`testlib.c`, `testfix.h` and `tests.sh PORT DRIVE` build Aura's own tests (356), and `runtests.sh` runs them in the guest.


On ARM64 all pass but one, which needs `Atomics`, left out of the Windows version on purpose (so does one check of `js_security`).
Some have time limits that an emulator does not keep; those pass with longer ones, or stay unfinished there: two pages that look for a SHA-256
in a worker. On 32-bit ARM the same, but three stress tests (`css_lazy`, `css_invalidate`, `forms_input_lifetime`) did not end in 15 minutes.

## Runs

In QEMU on both ports (2027-01-01), not on a real board: its tests, as above; Wikipedia over HTTPS; the installer and uninstaller. On
ARM64 also a search at DuckDuckGo, and a self-signed certificate refused. Not tried: downloads, and sites that are mostly scripts.
