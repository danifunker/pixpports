# BusyBox for PiXPSP1

[busybox-w32](https://github.com/rmyorston/busybox-w32) FRP-6354 for both ports of PiXPSP1 (Windows XP SP1 on the Raspberry Pi), 32-bit ARM and
ARM64: a Unix shell and some 170 tools in one program of about 600 KB (740 KB on ARM64): `sh` (also `bash`, with much of its syntax), `vi`, `awk`, `sed`, `grep`, `find`,
`tar`, `gzip`, `xz`, `diff`, `patch`, `less`, `make`, `wget` and more. An unofficial build. Licence: GPL 2 (`LICENSE.txt`).

    busybox sh                  # the shell; its tools work by their names there
    busybox vi file.txt         # a tool from cmd.exe
    busybox --install C:\bin    # a copy for every tool, to call them without "busybox"

This takes the place of Git Bash, whose MSYS2 is not made for XP or for 32-bit ARM. There is no `git` in it.

## Building

    ./build.sh                  # both ports: out/<port>/busybox

It needs what [`../curl`](../curl/README.PIXP.md) needs. The source is fetched once and checked.

## Changes

| What | Why |
|---|---|
| `patches/01-windows-xp.diff` | clang for Microsoft's headers does not say that it is GNU C |
| `patches/02-bc-64-bit-enum.diff` | `bc` kept 64 bits in an enumeration, which has 32 here: it refused `1;2` |
| `patches/03-printf-long-long.diff` | msvcrt.dll of XP does not know `%llu`: `wc` and `stat` printed nonsense |
| `patches/04-pipe-not-overlapped.diff` | the pipe to the TLS helper is read as an ordinary one, so it is opened as one |
| `patches/05-less-one-screen.diff` | `less -F`, which Git uses, showed nothing when the text fitted on one screen |
| `patches/06-vi-status-line.diff` | a file with a long path pushed the first line out of `vi`'s window |
| `-Os` in place of `-Oz` | with `-Oz` clang 18 makes wrong stack frames for 32-bit ARM Windows |
| `src/mingwex.c`, `getopt.c` and headers | what MinGW's library has and XP's has not: files are binary, wildcards are expanded, a few functions |
| `crt/xp/include/setjmp.h` of ruststdwinnt4 | on ARM64 a jump back over several functions ended the program |
| options | off: the UTF-8 manifest (Windows 10), `drop` and `su` (Vista), TLS and hashes by Windows, whose own of XP are too old; BusyBox has its own |

`wget` over https does not check certificates: use curl where that matters.

## Runs

In QEMU on both ports (2027-01-01), not on a real board: `test/check.sh`, 30 checks (arithmetic, functions, pipes, background jobs, `sed`, `awk`,
`tar`, `gzip`, `bzip2`, `unzip`, `find`, `bc`, hashes, https). `vi` and `less` by hand, in Git Bash (2027-01-02).
