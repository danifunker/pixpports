# FileZilla for PiXPSP1

FileZilla 3.9.0.5, the last FileZilla for Windows XP, for both ports of PiXPSP1 (Windows XP SP1 on the Raspberry Pi), 32-bit ARM and ARM64: files of
other machines by FTP, FTPS and SFTP. An unofficial build, not from the FileZilla project. Licence: GNU GPL 2 or later.

The encryption is newer than the program, for the one of 2014 no longer gets on with many servers: GnuTLS 3.8.9 (TLS 1.3), and for SFTP
the `fzsftp` of FileZilla 3.39.0 (ed25519 keys, newer ciphers). Settings are in `%APPDATA%\FileZilla`. Its 56 languages are in it.

- FileZilla 3.9 gets no more fixes from its project.
- Keys for SFTP are PuTTY's (`.ppk`), named in the settings or held by Pageant; Git Bash (`../git`) has Pageant and PuTTYgen.
- It does not look for updates, and the extension of Explorer's drag and drop is not here: drop into FileZilla's own window, or move files with its lists.

## Building

    ../sqlite/build.sh          # its source is used
    ./build.sh                  # both ports: out/<port>/FileZilla

It needs the SDK in PiXPSP1's build trees and a container with Microsoft C (`../common/ms.sh`) for wxWidgets 3.0.5 and FileZilla, and clang with
ruststdwinnt4 (`../common/nt4cc.sh`) for GMP 6.3.0, Nettle 3.10.1 and GnuTLS. `../nsis/make-installers.sh` makes the installer.

## Changes

| What | Why |
|---|---|
| `fzsftp` of 3.39.0 in place of its own, and the few lines of FileZilla that speak with it (`patches/01-filezilla-xp.diff`) | servers of today |
| `src/compat.c` | what those libraries ask of a C library newer than XP's: output formats like `%zu`, 64-bit file positions, `rand_s`, storage for threads |
| a manifest of our own (`src/filezilla.manifest`) | the original declares the prefix `asmv3` twice, one inside the other. Windows XP refuses it, and may stop with a blue screen (c000021a) after reading it; Microsoft describes [a fault much like it](https://learn.microsoft.com/en-us/archive/blogs/junfeng/windows-xp-may-reboot-when-encounter-certain-manifest-files) |
| `toolbar.cpp` | a fault of FileZilla with wxWidgets 3.0: the button with a list was made as a smaller object than wxWidgets writes to, which damaged memory and could end the program as it started |
| `tlssocket.cpp` | the dates of certificates on the 32-bit port: GnuTLS counts time in 32 bits there, the rest in 64 |
| `local_filesys.cpp`, `filelistctrl.h`, `winnet.c`, wxWidgets' `treectrl.cpp` | the compiler, and names that the headers of XP have not got |

## Runs

In QEMU on both ports (2027-01-02), not on a real board: FTP with TLS 1.3, with the question about an unknown certificate; SFTP with an ed25519 key from
Pageant, with the question about an unknown host key; a download of 3 MB, the same bit for bit; uploads; the question about a file that exists.
Not tried: the site manager at length, resuming, comparing folders, proxies, languages other than English.
