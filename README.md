# pixpports

Programs and libraries ported to **PiXPSP1** (Windows XP SP1 on the Raspberry Pi), for both of its ports,
32-bit ARM and ARM64, built with its tool chain: Microsoft C against the headers and libraries of its
Windows XP tree.

| Port | Build tree (`PIXP_BUILD`) | State |
|---|---|---|
| 32-bit ARM | `work/RASPI` | every component below builds; see "Runs" |
| ARM64 | `work64/RASPI` | SDL, Chocolate Doom and SDL Quake build (2026-12-14); Irrlicht and irrtest not built yet; WinCDEmu builds; DOSBox builds |

## What is here

| Directory | What | Licence | State |
|---|---|---|---|
| `irrlicht/` | The Irrlicht engine 1.8.5 as a static library (`irrlicht.lib`), with the libraries it carries (zlib, libpng, jpeglib, bzip2, lzma, aesGladman). Drivers: Direct3D 8, OpenGL, and its two software renderers (`irrtest` in the emulator: Burning's Video and OpenGL draw the test; Direct3D 8 on the reference device ends early, not looked at). | zlib (and those of the libraries, in their directories) | compiles and links whole |
| `irrtest/` | A test with no media: a textured, lit, spinning cube and a sphere through it, by the driver named on the command line; prints the frames per second. | zlib | see "Runs" |
| `sdl12/` | SDL 1.2.15 as a static library (`sdl.lib`, with `sdlmain.lib`): video through DirectDraw and GDI, sound through DirectSound and the wave device. With it `sdl12/mixer` (SDL_mixer 1.2.12: WAVE, AIFF, VOC, MIDI through the MIDI device of Windows) and `sdl12/net` (SDL_net 1.2.8). | LGPL 2.1 (SDL), zlib (SDL_mixer, SDL_net) | compiles and links whole |
| `chocdoom/` | Chocolate Doom 2.3.0: `chocolate-doom.exe`. Needs an IWAD: Freedoom (BSD licence, freedoom.github.io) or the Doom of id Software. | GPL 2 or later | compiles and links whole |
| `sdlquake/` | SDL Quake 1.0.9: `sdlquake.exe`, the WinQuake of id Software's source release over SDL, software renderer in C. Single player only here (the no-network module). Needs `id1\pak0.pak`. | GPL 2 | compiles and links whole |
| `dosbox/` | DOSBox SVN trunk r4494: `dosbox.exe`, with its recompiling core for both processors. Built by `dosbox/build-sdk.sh` with the SDK of PiXPSP1, not by `build.sh`. See [`dosbox/README.PIXP.md`](dosbox/README.PIXP.md). | GPL 2 or later | runs in the emulator on both ports |
| `7zip/` | 7-Zip 26.07, whole, with its installer. Built by `7zip/build.sh` with the SDK. See [`7zip/README.PIXP.md`](7zip/README.PIXP.md). | LGPL, with the unRAR restriction | runs in the emulator on both ports |
| `notepadpp/` | Notepad++ 7.9.2, the last version for Windows XP. Built by `notepadpp/build.sh` with the SDK. See [`notepadpp/README.PIXP.md`](notepadpp/README.PIXP.md). | GPL | runs in the emulator on both ports |
| `curl/` | curl 8.24.0 with Mbed TLS: TLS 1.3 and HTTP/2. Built by `curl/build.sh`. See [`curl/README.PIXP.md`](curl/README.PIXP.md). | curl licence; Apache 2.0, MIT, zlib | runs in the emulator on both ports |
| `ffmpeg/` | FFmpeg 8.1.4: `ffmpeg.exe`, `ffprobe.exe`. See [`ffmpeg/README.PIXP.md`](ffmpeg/README.PIXP.md). | LGPL 3 or later | runs in the emulator on both ports |
| `busybox/` | busybox-w32 FRP-6354: a Unix shell and some 170 tools in one program. See [`busybox/README.PIXP.md`](busybox/README.PIXP.md). | GPL 2 | runs in the emulator on both ports |
| `mupdf/` | MuPDF 1.28.7: a viewer of PDF files and `mutool`, with an installer. See [`mupdf/README.PIXP.md`](mupdf/README.PIXP.md). | AGPL 3 | runs in the emulator on both ports |
| `legcon/` | legcon 0.1.0: files and terminals of other machines (SFTP, FTP, SMB, Gopher and more), with an installer. See [`legcon/README.PIXP.md`](legcon/README.PIXP.md). | AGPL 3 | runs in the emulator on both ports |
| `aura/` | Aura 0.10.0: a web browser with its own engine, with an installer. See [`aura/README.PIXP.md`](aura/README.PIXP.md). | MIT | runs in the emulator on both ports |
| `python/` | Python 3.9.25 with OpenSSL 3.5, SQLite and pip, with an installer. See [`python/README.PIXP.md`](python/README.PIXP.md). | PSF licence | runs in the emulator on both ports |
| `vlc/` | VLC 3.0.22, with a window of its own in place of the Qt one, and an installer. See [`vlc/README.PIXP.md`](vlc/README.PIXP.md). | GPL 2 or later | runs in the emulator on both ports |
| `sqlite/` | SQLite 3.55.0: the shell `sqlite3`, `sqldiff` and the library, with an installer. See [`sqlite/README.PIXP.md`](sqlite/README.PIXP.md). | public domain | runs in the emulator on both ports |
| `windirstat/` | WinDirStat 1.1.2: shows what fills a disk, with an installer. See [`windirstat/README.PIXP.md`](windirstat/README.PIXP.md). | GPL 2 | runs in the emulator on both ports |
| `winmerge/` | WinMerge 2011: compares and merges files and folders, with an installer. See [`winmerge/README.PIXP.md`](winmerge/README.PIXP.md). | GPL 2 or later | runs in the emulator on both ports |
| `frhed/` | frhed 1.0.25: a hex editor, with an installer. See [`frhed/README.PIXP.md`](frhed/README.PIXP.md). | GPL 2 or later | runs in the emulator on both ports |
| `prochacker/` | Process Hacker 2.39: processes, services and connections, with an installer. See [`prochacker/README.PIXP.md`](prochacker/README.PIXP.md). | GPL 3 or later | runs in the emulator on both ports |
| `filezilla/` | FileZilla 3.9.0.5, the last one for Windows XP, with the encryption of newer ones (TLS 1.3, ed25519), with an installer. See [`filezilla/README.PIXP.md`](filezilla/README.PIXP.md). | GPL 2 or later | runs in the emulator on both ports |
| `git/` | Git 2.98.0 with the shell of BusyBox and PuTTY's SSH, as a "Git Bash", with an installer. See [`git/README.PIXP.md`](git/README.PIXP.md). | GPL 2 | runs in the emulator on both ports |
| `pixpmon/` | PiXPMon 1.0, written here: shows what programs do with the registry and files, with an installer. See [`pixpmon/README.PIXP.md`](pixpmon/README.PIXP.md). | MIT | runs in the emulator on both ports |
| `common/` | What these from `curl/` on share: the build with clang, functions XP has not got, their tests, the licences of every download (`licenses.sh`) and the packages of a release (`package.sh`). | | |
| `nsis/` | NSIS 3.12 making installers for both ports: those of every program above with a window, and of SQLite and Git. See [`nsis/README.PIXP.md`](nsis/README.PIXP.md). | zlib, CPL | the installers run in the emulator on both ports |
| `wincdemu/` | WinCDEmu 4.1, the virtual CD/DVD drive: the patches and build scripts of its port (the sources stay in sysprogs' repositories). Built by PiXPSP1's `apps/wincdemu.sh`, not by `build.sh`. See [`wincdemu/README.md`](wincdemu/README.md). | LGPL | builds for both ports; installs on ARM64 in the emulator |

## Downloads

The [wiki](https://github.com/danifunker/pixpports/wiki) lists every release, with its licence.

## Building

A build tree of PiXPSP1 is needed (its `build/make-xplib.sh` does the work):

    ./build.sh                      # every component of components.lst
    ./build.sh irrtest              # one
    PIXP_BUILD=/path/to/work/RASPI ./build.sh

`build.sh` copies this repository into the build tree as `ported/pixpports` and builds each component (a
directory with a `sources` file, as in the XP tree). Images land in the build tree's `obj/xp/image`.

For ARM64 (the 64-bit port of PiXPSP1), the same with its ARM64 build tree:

    PIXP_BUILD=/path/to/work64/RASPI ./build.sh sdl12 sdl12/main sdl12/mixer sdl12/net chocdoom sdlquake

The ARM64 build of 2026-12-14 made `chocolate-doom.exe` and `sdlquake.exe` (built, not yet run; Irrlicht and
irrtest were not built for ARM64).

Rules the build tool sets: directory names are lower case (Irrlicht's `source/Irrlicht` and `aesGladman` are
renamed), and `project.mk` stands at the root.

## Changes to the sources of others

Each is marked `pixpports` in the file.

| File | Change | Why |
|---|---|---|
| `irrlicht/include/irrXML.h` | the `xmlChar(wchar_t)` constructor only where `wchar_t` is a type of its own | the XP build has `wchar_t` as `unsigned short`: it was the `unsigned short` constructor twice |
| `irrlicht/include/irrTypes.h` | `swprintf_s`/`sprintf_s` only with a run-time that has them (`__STDC_SECURE_LIB__`) | msvcrt.dll of XP has no `_s` functions |
| `irrlicht/source/irrlicht/os.cpp` | `_byteswap_*` and `_localtime_s` likewise | the same |
| `irrlicht/source/irrlicht/sources` (new) | Direct3D 8 on, Direct3D 9 off, the joystick through winmm, not DirectInput | the port has d3d8.dll and no d3d9.dll; dinput8.lib resolves to the wrong library |
| `sdl12/src/video/windx5/SDL_dx5events.c` | `event >= WAIT_OBJECT_0` taken out of a condition | always true (WAIT_OBJECT_0 is 0), an error in the XP build (C4296) |
| `sdl12/mixer/music.c` | `strtok` where the run-time has no `strtok_s` | msvcrt.dll of XP |
| `chocdoom/sources` (new) | `vsnprintf`, `mkdir`, `putenv`, `strdup`, `stricmp`, `strnicmp` defined to the underscore names | msvcrt.lib of the XP build has those alone |
| `sdlquake/*.c, *.h` | `_WIN32` renamed `QUAKE_WIN32_BACKEND` (never defined) in the game's files | those blocks are WinQuake's own DirectDraw, DirectSound and MGL back end; the SDL one is used |
| `sdlquake/sys_sdl.c`, `console.c`, `chase.c` | the headers of Microsoft C in place of unistd.h and sys/time.h; the routine that makes code writable left empty; a missing declaration | Unix-only lines of the SDL port |
| `sdlquake/d_polyse.c`, `r_alias.c`, `r_draw.c`, `r_edge.c`, `r_main.c`, `r_surf.c` | the cache alignment and the edge cache offsets in `size_t`, a row step by a byte pointer | `long` is 32 bits on 64-bit Windows: the pointers were cut |
| `sdlquake/pr_cmds.c`, `pr_edict.c`, `sv_main.c` | `pr_string_temp` allocated in the hunk; the map name, start spot and world model name copied there (`ED_NewString`) | QuakeC keeps a string as its offset from `pr_strings` in an int: on a 64-bit system the program's static data is more than 2 GB from the hunk |

D3DX 8, which Irrlicht's Direct3D 8 driver calls for mipmaps and shader assembly, is PiXPSP1's own
(`ported/multimedia/directx/dxg/d3dx8`): `D3DXFilterTexture` is written, `D3DXAssembleShader` returns
E_NOTIMPL (no shader materials).

## Runs

In the emulator (QEMU, raspi3ap), on an installation of PiXPSP1 of 2026-11-30:

- `irrtest burnings`, `irrtest opengl` (35 frames a second at 320x240 on XP's software OpenGL): the scene as it should be.
- `chocolate-doom -iwad freedoom1.wad -window -nosound`: the demo of Freedoom plays.
- `sdlquake -nosound` with LibreQuake 0.09 (lite) in `id1\`: a level is drawn.

Not tried: sound, full screen, a real board.
