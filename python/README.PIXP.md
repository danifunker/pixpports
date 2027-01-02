# Python for PiXPSP1

Python 3.9.25 for both ports of PiXPSP1 (Windows XP SP1 on the Raspberry Pi), 32-bit ARM and ARM64, with OpenSSL 3.5.10, SQLite
3.55.0, bzip2, liblzma and libffi. An unofficial build, not from the Python Software Foundation. Licence: that of Python
(`LICENSE.txt`), and those in `licenses/`.

Python left Windows XP with 3.5, and 3.9 is the last version whose own code can be brought back with few changes; the Python
project ended its support in October 2025, so nobody mends its security any more.

Left out: Tk (`tkinter`, IDLE, `turtle`), `msilib`, and Bluetooth sockets.

- **HTTPS** works as on other systems: TLS 1.2 and 1.3, certificates checked. The authorities are Windows XP's and those in
  `cacert.pem` (Mozilla's list), which you can replace by a newer one.
- **pip:** `python -m ensurepip`, then `python -m pip install NAME`. Packages in plain Python work. Those with compiled parts do not,
  unless you compile them for this port: the ready ones on PyPI are for newer Windows. So are the `.exe` files that pip makes in
  `Scripts`; use `python -m NAME`.

The files of 2027-01-02 replace those of 2027-01-01, in which `python -m http.server` could not start without an address (`-b`).

## Known faults

With a `-c` or script that ends while an `asyncio` connection is open, a "loop is closed" message appears: so it does on any Windows with 3.9.
Numbers below 2.2e-308 become 0 in `exp` and `erfc`, and `tan` is off right beside a quarter turn: that is the C library of PiXPSP1.

## Building

    ./build.sh                  # both ports: out/<port>/Python39
    ../nsis/make-installers.sh  # the installers

It needs what [`../curl`](../curl/README.PIXP.md) needs, the headers of the Windows XP SDK, and for OpenSSL (`ssl.sh`) Perl and make.
The sources are fetched once and checked.

## Changes

- `patches/01-python-windows-xp.diff`: what Python 3.9 takes from Windows Vista to 8.1, asked for when it runs or done in another way. The
  way is that of R-YaTian's Python 3.8.20 for Windows XP, brought to 3.9.25. `asyncio` connects in a thread, since PiXPSP1 has no
  `ConnectEx`; `subprocess`, without lists of
  handles to inherit, starts one program at a time so that none gets the pipes of another.
- `patches/02-libffi-windows-arm64.diff`: calls and callbacks for this compiler.
- `src/`: `pyxp.h` and `pyxp.c` (functions of newer Windows and C libraries; `getaddrinfo` without the IPv6 answers that XP gives even where
  IPv6 is not installed, with which `python -m http.server` could not start; and four of mathematics that PiXPSP1 gets wrong at the edges), `ffi_arm.S` (libffi's assembly for 32-bit
  ARM), the starts of the programs.


## Runs

In QEMU on both ports (2027-01-01), not on a real board: the installer and uninstaller; SQLite, compression, `ctypes` with callbacks, `subprocess`, sockets,
`asyncio`, `venv`, the web server of `http.server`; on ARM64 HTTPS, with three kinds of bad certificate refused, and pip.

Of Python's own tests some 40 files were run on ARM64 and 20 on 32-bit ARM, not the rest. What fails in them: the numbers above; IPv6, which XP has not installed;
a list of handles for `subprocess`; two checks of `asyncio` and one of `concurrent.futures`, which may be the slow emulator and were not looked into.
