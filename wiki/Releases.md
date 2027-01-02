# Releases

Each app has releases of its own; the tag is `<app>-<version>`.

| Date | App | Release | Licence |
|---|---|---|---|
| 2027-01-01 | 7-Zip 26.07 | [7zip-26.07](https://github.com/danifunker/pixpports/releases/tag/7zip-26.07) | LGPL, with the unRAR restriction |
| 2027-01-01 | Aura 0.10.0 | [aura-0.10.0](https://github.com/danifunker/pixpports/releases/tag/aura-0.10.0) | MIT; QuickJS-ng MIT, Mbed TLS Apache 2.0, fonts mostly OFL |
| 2027-01-01 | BusyBox (busybox-w32 FRP-6354) | [busybox-FRP-6354](https://github.com/danifunker/pixpports/releases/tag/busybox-FRP-6354) | GPL 2 |
| 2027-01-01 | curl 8.24.0 | [curl-8.24.0](https://github.com/danifunker/pixpports/releases/tag/curl-8.24.0) | curl (MIT style); Mbed TLS Apache 2.0, nghttp2 MIT, zlib |
| 2027-01-01 | DOSBox SVN r4494 | [dosbox-r4494](https://github.com/danifunker/pixpports/releases/tag/dosbox-r4494) | GPL 2 or later; SDL 1.2 LGPL 2.1 |
| 2027-01-01 | FFmpeg 8.1.4 | [ffmpeg-8.1.4](https://github.com/danifunker/pixpports/releases/tag/ffmpeg-8.1.4) | LGPL 3 or later; Mbed TLS Apache 2.0, zlib |
| 2027-01-01 | legcon 0.1.0 | [legcon-0.1.0](https://github.com/danifunker/pixpports/releases/tag/legcon-0.1.0) | AGPL 3 |
| 2027-01-01 | MuPDF 1.28.7 | [mupdf-1.28.7](https://github.com/danifunker/pixpports/releases/tag/mupdf-1.28.7) | AGPL 3 |
| 2027-01-01 | Notepad++ 7.9.2 | [npp-7.9.2](https://github.com/danifunker/pixpports/releases/tag/npp-7.9.2) | GPL 2 or later; Scintilla, Boost |
| 2027-01-01 | Python 3.9.25 | [python-3.9.25](https://github.com/danifunker/pixpports/releases/tag/python-3.9.25) | PSF licence; OpenSSL Apache 2.0, others free |
| 2027-01-01 | VLC 3.0.22 | [vlc-3.0.22](https://github.com/danifunker/pixpports/releases/tag/vlc-3.0.22) | GPL 2 or later; FFmpeg LGPL 2.1, FreeType, libdvbpsi, zlib |
| 2027-01-02 | FileZilla 3.9.0.5 | [filezilla-3.9.0.5](https://github.com/danifunker/pixpports/releases/tag/filezilla-3.9.0.5) | GPL 2 or later; wxWidgets, GnuTLS LGPL 2.1, GMP and Nettle LGPL 3, PuTTY MIT |
| 2027-01-02 | frhed 1.0.25 | [frhed-1.0.25](https://github.com/danifunker/pixpports/releases/tag/frhed-1.0.25) | GPL 2 or later |
| 2027-01-02 | Git Bash (Git 2.98.0) | [git-2.98.0](https://github.com/danifunker/pixpports/releases/tag/git-2.98.0) | GPL 2; PuTTY MIT, curl, Mbed TLS Apache 2.0 |
| 2027-01-02 | PiXPMon 1.0 | [pixpmon-1.0](https://github.com/danifunker/pixpports/releases/tag/pixpmon-1.0) | MIT |
| 2027-01-02 | Process Hacker 2.39 | [prochacker-2.39](https://github.com/danifunker/pixpports/releases/tag/prochacker-2.39) | GPL 3 or later |
| 2027-01-02 | SQLite 3.55.0 | [sqlite-3.55.0](https://github.com/danifunker/pixpports/releases/tag/sqlite-3.55.0) | public domain |
| 2027-01-02 | WinDirStat 1.1.2 | [windirstat-1.1.2](https://github.com/danifunker/pixpports/releases/tag/windirstat-1.1.2) | GPL 2 |
| 2027-01-02 | WinMerge 2011 | [winmerge-2011](https://github.com/danifunker/pixpports/releases/tag/winmerge-2011) | GPL 2 or later |

## Files

- `<app>-<version>-pixpsp1-<port>.zip`: one directory with the program, `README-PIXP.txt` and `licenses`. The port is `arm64` or `arm32`.
- `<app>-<version>-pixpsp1-<port>-setup.exe`: the installer, where there is one. `/S` installs without questions.
- `<app>-<version>-pixpsp1-src.zip`: the original source, the patches and the build scripts. The GPL, LGPL and AGPL ask for it beside the program.
- `SHA256SUMS.txt`: the checksums of that release.

## Adding a release

1. Build the app (`<app>/build.sh`), then `common/package.sh`. It stops when a licence is missing: `common/licenses.sh` has the list.
2. Test the files of `release/` on both ports, and write in the app's `README.PIXP.md` and on [[Status]] what was tried.
3. Commit and push, then `common/publish.sh <app> <version>` makes the release, with its checksums.
4. Add the app to `wiki/make.py`, run it, and push `wiki/*.md` to `https://github.com/danifunker/pixpports.wiki.git`.

## What never goes in

Headers or libraries of Windows, games and their data, and programs without a licence that allows passing them on.
