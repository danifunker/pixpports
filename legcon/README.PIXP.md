# legcon for PiXPSP1

[legcon](https://github.com/danifunker/legcon) 0.1.0 for both ports of PiXPSP1 (Windows XP SP1 on the Raspberry Pi), 32-bit ARM and
ARM64: files and terminals of other machines, old and new, over SSH/SFTP, FTP, Telnet, SMB, NFS, AFP, Gopher and more.
`legcon.exe` is the program, `lc.exe` the same for the command line (`lc --help`). Licence: GNU Affero GPL 3
(`COPYING.txt`); those of the Rust packages in it are in `licenses/`.

## Building

    ./build.sh                  # both ports: out/<port>/legcon
    ../nsis/make-installers.sh  # the installers

It needs Rust 1.90 and [ruststdwinnt4](https://github.com/danifunker/ruststdwinnt4), Rust's standard library for old Windows. It
builds commit 477c502; `LEGCON=DIR` builds another checkout.

## Changes

| What | Why |
|---|---|
| `patches/01-windows-xp.diff` | `src/xp.rs`: the folder and file pickers, and the message boxes with buttons of their own, are Vista's; the older ones of XP take their place. `build.rs`: XP refuses a manifest with the block about administrators that the linker puts in |
| `crates.py` | two packages patched: `dirs-sys` and `windows-core` call functions XP has not got |
| `src/xpimp.c` | the few functions of Vista the Rust packages link to |

## Runs

In QEMU on both ports (2027-01-01), not on a real board: the main window and the setup dialog, and with `lc` a listing over FTP,
Gopher and SFTP. Not tried: copying in the window, and the other protocols.
