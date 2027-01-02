#!/usr/bin/env python3
"""make.py: writes the wiki's Home.md and Releases.md from APPS below and the sizes of the files in ../release (package.sh
makes them). A release is one app at one version, its tag <app>-<version>. To publish: gh release create, then push the pages
to the wiki's repository (Releases.md says how)."""
import os
H = os.path.dirname(os.path.abspath(__file__)); R = H + '/../release/'; URL = 'https://github.com/danifunker/pixpports'
# app, version, name, what, licence, upstream, installer, date
APPS = [
 ('7zip', '26.07', '7-Zip 26.07', 'archives: file manager and command line', 'LGPL, with the unRAR restriction', 'https://www.7-zip.org/', 1, '2027-01-01'),
 ('aura', '0.10.0', 'Aura 0.10.0', 'web browser with its own engine; young, and not reviewed for security', 'MIT; QuickJS-ng MIT, Mbed TLS Apache 2.0, fonts mostly OFL', 'https://github.com/GenSayer/aura', 1, '2027-01-01'),
 ('busybox', 'FRP-6354', 'BusyBox (busybox-w32 FRP-6354)', 'a Unix shell with some 170 tools', 'GPL 2', 'https://github.com/rmyorston/busybox-w32', 0, '2027-01-01'),
 ('curl', '8.24.0', 'curl 8.24.0', 'downloads, with TLS 1.3 and HTTP/2', 'curl (MIT style); Mbed TLS Apache 2.0, nghttp2 MIT, zlib', 'https://curl.se/', 0, '2027-01-01'),
 ('dosbox', 'r4494', 'DOSBox SVN r4494', 'DOS programs and games', 'GPL 2 or later; SDL 1.2 LGPL 2.1', 'https://www.dosbox.com/', 1, '2027-01-01'),
 ('ffmpeg', '8.1.4', 'FFmpeg 8.1.4', 'converts video and sound; command line', 'LGPL 3 or later; Mbed TLS Apache 2.0, zlib', 'https://ffmpeg.org/', 0, '2027-01-01'),
 ('legcon', '0.1.0', 'legcon 0.1.0', 'files and terminals of other machines: SFTP, FTP, SMB, Gopher and more', 'AGPL 3', 'https://github.com/danifunker/legcon', 1, '2027-01-01'),
 ('mupdf', '1.28.7', 'MuPDF 1.28.7', 'PDF viewer, and mutool', 'AGPL 3', 'https://mupdf.com/', 1, '2027-01-01'),
 ('npp', '7.9.2', 'Notepad++ 7.9.2', 'text editor; the last version for Windows XP', 'GPL 2 or later; Scintilla, Boost', 'https://notepad-plus-plus.org/', 1, '2027-01-01'),
 ('python', '3.9.25', 'Python 3.9.25', 'the programming language, with OpenSSL 3.5, SQLite and pip; without Tk', 'PSF licence; OpenSSL Apache 2.0, others free', 'https://www.python.org/', 1, '2027-01-02'),
 ('vlc', '3.0.22', 'VLC 3.0.22', 'video and sound player, with a simple window in place of the Qt one', 'GPL 2 or later; FFmpeg LGPL 2.1, FreeType, libdvbpsi, zlib', 'https://www.videolan.org/vlc/', 1, '2027-01-01'),
 ('sqlite', '3.55.0', 'SQLite 3.55.0', 'the database: command line, sqldiff and library', 'public domain', 'https://www.sqlite.org/', 1, '2027-01-02'),
 ('windirstat', '1.1.2', 'WinDirStat 1.1.2', 'shows what fills a disk', 'GPL 2', 'https://windirstat.net/', 1, '2027-01-02'),
 ('winmerge', '2011', 'WinMerge 2011', 'compares and merges files and folders', 'GPL 2 or later', 'https://github.com/datadiode/winmerge2011', 1, '2027-01-02'),
 ('frhed', '1.0.25', 'frhed 1.0.25', 'hex editor', 'GPL 2 or later', 'https://github.com/datadiode/frhed', 1, '2027-01-02'),
 ('prochacker', '2.39', 'Process Hacker 2.39', 'processes, services and connections', 'GPL 3 or later', 'https://github.com/winsiderss/systeminformer', 1, '2027-01-02'),
 ('filezilla', '3.9.0.5', 'FileZilla 3.9.0.5', 'FTP, FTPS and SFTP; the last version for Windows XP, with newer encryption', 'GPL 2 or later; wxWidgets, GnuTLS LGPL 2.1, GMP and Nettle LGPL 3, PuTTY MIT', 'https://filezilla-project.org/', 1, '2027-01-02'),
 ('git', '2.98.0', 'Git Bash (Git 2.98.0)', 'Git, with a Unix shell and SSH', 'GPL 2; PuTTY MIT, curl, Mbed TLS Apache 2.0', 'https://git-scm.com/', 1, '2027-01-02'),
 ('pixpmon', '1.0', 'PiXPMon 1.0', 'shows what programs do with the registry and files, like Regmon and Filemon', 'MIT', 'https://github.com/danifunker/pixpports/tree/main/pixpmon', 1, '2027-01-02'),
]
ELSEWHERE = {'dosbox-r4494-pixpsp1-arm64.zip': 1046152, 'dosbox-r4494-pixpsp1-arm32.zip': 989561}   # (published before package.sh)
def size(n):
    b = ELSEWHERE.get(n) or os.path.getsize(R + n)
    return f'{b / 1e6:.1f} MB' if b >= 1e6 else f'{b / 1e3:.0f} KB'
def link(app, ver, text, n): return f'[{text}]({URL}/releases/download/{app}-{ver}/{n}) ({size(n)})'
def cells(a):
    app, ver = a[:2]; out = []
    for port in ('arm64', 'arm32'):
        n = f'{app}-{ver}-pixpsp1-{port}'; c = []
        if a[6]: c.append(link(app, ver, 'installer', n + '-setup.exe'))
        c.append(link(app, ver, 'zip', n + '.zip')); out.append('<br>'.join(c))
    out.append(f'[tag {app}-{ver}]({URL}/tree/{app}-{ver})' if app == 'dosbox' else link(app, ver, 'source', f'{app}-{ver}-pixpsp1-src.zip')); return out
head = '''# pixpports

Programs for [PiXPSP1](https://github.com/danifunker/PiXPSP1), Windows XP SP1 on the Raspberry Pi, for both of its ports: ARM64 and 32-bit ARM. Unofficial ports, not from the original authors.

## Downloads

| App | What it is | ARM64 | 32-bit ARM | Source | Licence |
|---|---|---|---|---|---|
'''
rows = ''.join(f'| [{a[2]}]({a[5]}) | {a[3]} | ' + ' | '.join(cells(a)) + f' | {a[4]} |\n' for a in APPS)
tail = f'''
Not sure which port you have? Take ARM64 for the 64-bit PiXPSP1. The two do not run each other's programs.

## Licences

Every download has the licences of the program and of every library in it: in the `licenses` directory of a zip, where `README.txt` says which is for what, and after installing, in `licenses` in the program's directory (7-Zip: `License.txt`). DOSBox's zip has them as `COPYING.txt` and `COPYING.SDL.txt`. The source downloads hold the original source, the patches and the build scripts.

## Tested

All of it in QEMU, on both ports; **nothing on a real Raspberry Pi yet**. [[Status]] says what was tried and what was not.

## Pages

- [[Releases]]: the list of releases, and how to add one
- [[Status]]: what was tested
- [[PiXPMon]]: how to use it, with pictures
- [Repository]({URL}): patches, build scripts, and a README for each port
'''
open(H + '/Home.md', 'w').write(head + rows + tail)
rel = '''# Releases

Each app has releases of its own; the tag is `<app>-<version>`.

| Date | App | Release | Licence |
|---|---|---|---|
''' + ''.join(f'| {a[7]} | {a[2]} | [{a[0]}-{a[1]}]({URL}/releases/tag/{a[0]}-{a[1]}) | {a[4]} |\n' for a in sorted(APPS, key=lambda a: (a[7], a[0])))
rel += f'''
## Files

- `<app>-<version>-pixpsp1-<port>.zip`: one directory with the program, `README-PIXP.txt` and `licenses`. The port is `arm64` or `arm32`.
- `<app>-<version>-pixpsp1-<port>-setup.exe`: the installer, where there is one. `/S` installs without questions.
- `<app>-<version>-pixpsp1-src.zip`: the original source, the patches and the build scripts. The GPL, LGPL and AGPL ask for it beside the program.
- `SHA256SUMS.txt`: the checksums of that release.

## Adding a release

1. Build the app (`<app>/build.sh`), then `common/package.sh`. It stops when a licence is missing: `common/licenses.sh` has the list.
2. Test the files of `release/` on both ports, and write in the app's `README.PIXP.md` and on [[Status]] what was tried.
3. Commit and push, then `common/publish.sh <app> <version>` makes the release, with its checksums.
4. Add the app to `wiki/make.py`, run it, and push `wiki/*.md` to `{URL}.wiki.git`.

## What never goes in

Headers or libraries of Windows, games and their data, and programs without a licence that allows passing them on.
'''
open(H + '/Releases.md', 'w').write(rel)
