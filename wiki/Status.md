# Status

"Tested" means run in QEMU on that port (raspi3b for 32-bit ARM, virt for ARM64), 2027-01-01. Nothing has run on a real Raspberry Pi.

| App | Tested on both ports | On one port only | Not tried |
|---|---|---|---|
| 7-Zip 26.07 | installer, 7z, zip, tar, wim, xz, file manager, Explorer's menu | | RAR's own compression |
| BusyBox | 30 checks: shell, awk, sed, tar, gzip, unzip, bc, https | | vi and line editing at length |
| curl 8.24.0 | TLS 1.3 and 1.2, HTTP/2, three kinds of bad certificate refused, two downloads at once | | protocols other than HTTPS |
| DOSBox r4494 | both cores, DOS/4GW and CWSDPMI games | sound: ARM64 | joystick, MIDI, IPX, modem |
| FFmpeg 8.1.4 | MPEG-4 and AAC encoded; video decoded to the same bits as on a PC; https | | most formats |
| legcon 0.1.0 | main window, setup, listings over FTP, Gopher and SFTP | uninstaller: ARM64 | copying in the window, SMB, NFS, AFP |
| MuPDF 1.28.7 | PDF files shown, drawn with mutool, damaged ones refused; opening from Windows | uninstaller: ARM64 | XPS, CBZ, forms |
| Notepad++ 7.9.2 | installer, editing, colours, regular expressions, saving | | printing, macros |

## Known limits

- BusyBox's `wget`, and FFmpeg unless `-tls_verify 1` is given, do not check certificates. curl does.
- FFmpeg has no H.264, HEVC or MP3 encoder and no `ffplay`.
- MuPDF's viewer has no menu and does not print.
- Notepad++ has no updater and no list of plug-ins.
