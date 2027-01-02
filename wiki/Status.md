# Status

"Tested" means run in QEMU on that port (raspi3b for 32-bit ARM, virt for ARM64), 2027-01-01 and 2027-01-02. Nothing has run on a real Raspberry Pi.

| App | Tested on both ports | On one port only | Not tried |
|---|---|---|---|
| 7-Zip 26.07 | installer, 7z, zip, tar, wim, xz, file manager, Explorer's menu | | RAR's own compression |
| Aura 0.10.0 | its own 356 tests, but a few that an emulator is too slow for; installer and uninstaller; Wikipedia over HTTPS | search at DuckDuckGo, a self-signed certificate refused: ARM64 | downloads, sites that are mostly scripts |
| BusyBox | 30 checks: shell, awk, sed, tar, gzip, unzip, bc, https | | `less -F` shows nothing on one screen in this release; the one in Git Bash is mended |
| curl 8.24.0 | TLS 1.3 and 1.2, HTTP/2, three kinds of bad certificate refused, two downloads at once | | protocols other than HTTPS |
| DOSBox r4494 | both cores, DOS/4GW and CWSDPMI games | sound: ARM64 | joystick, MIDI, IPX, modem |
| FFmpeg 8.1.4 | MPEG-4 and AAC encoded; video decoded to the same bits as on a PC; https | | most formats |
| legcon 0.1.0 | main window, setup, listings over FTP, Gopher and SFTP | uninstaller: ARM64 | copying in the window, SMB, NFS, AFP |
| MuPDF 1.28.7 | PDF files shown, drawn with mutool, damaged ones refused; opening from Windows | uninstaller: ARM64 | XPS, CBZ, forms |
| Notepad++ 7.9.2 | installer, editing, colours, regular expressions, saving | | printing, macros |
| Python 3.9.25 | installer and uninstaller; SQLite, compression, ctypes, subprocess, sockets, asyncio; part of its own test suite | HTTPS, three kinds of bad certificate refused, pip: ARM64 | packages with compiled parts; the rest of the suite |
| VLC 3.0.22 | installer and uninstaller; H.264 with AAC, subtitles, playlist, full screen, snapshots, keys | VP8 with Vorbis: ARM64 | network streams, most formats, listening to the sound |
| SQLite 3.55.0 | the shell (full-text search, JSON, backup and more), sqldiff, sqlite3_rsync; installer and uninstaller | | the library from a program |
| WinDirStat 1.1.2 | a folder and a disk scanned, the map; installer and uninstaller | | cleaning up |
| WinMerge 2011 | files and folders compared, copied and saved; installer and uninstaller | | plug-ins |
| frhed 1.0.25 | a file opened, changed and saved, finding; installer and uninstaller | | templates, whole disks |
| Process Hacker 2.39 | the three pages, system information, threads with stacks, modules, handles; installer and uninstaller | | ending and suspending, changing services |
| FileZilla 3.9.0.5 | FTP with TLS 1.3, SFTP with a key, downloads and uploads, questions about certificates and host keys; installer and uninstaller | | resuming, proxies, other languages |
| Git Bash 2.98.0 | clone and push over https and SSH, GitHub, conflicts, stash, rebase, submodules, commit with vi; installer and uninstaller | the question about an unknown SSH server: ARM64 | large repositories |
| PiXPMon 1.0 | registry, file and process events, the filter, saving; installer and uninstaller | finding, jumping to a key: ARM64 | USB and network drives |

## Known limits

- BusyBox's `wget`, and FFmpeg unless `-tls_verify 1` is given, do not check certificates. curl does.
- FFmpeg has no H.264, HEVC or MP3 encoder and no `ffplay`.
- MuPDF's viewer has no menu and does not print.
- Notepad++ has no updater and no list of plug-ins.
- Aura has had no security review. Do not use it for a bank.
- Python 3.9 gets no more security fixes from its project. There is no Tk.
- VLC has a simple window in place of its usual one; no https streams, AV1, DVD menus or settings window.
- FileZilla 3.9 and Process Hacker 2.39 get no more fixes from their projects. FileZilla's encryption here is of 2025.
- Git Bash has the shell of BusyBox, not the real bash: no arrays. SSH keys are PuTTY's `.ppk`.
- PiXPMon's driver stays loaded until Windows restarts.
