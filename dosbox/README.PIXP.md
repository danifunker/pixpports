# DOSBox for PiXPSP1

DOSBox (the original, not a fork), SVN trunk r4494, GPL 2 or later (`COPYING`), for both ports: 32-bit ARM and
ARM64. The trunk and not the release 0.74-3, because only the trunk has a recompiling core for ARM64.
`src`, `include` and `docs` are those of the trunk; changes are marked `pixpports` or `PIXP` in the files.

## Building

    ../build.sh sdl12 sdl12/main sdl12/net                # once in each build tree (see ../README.md)
    ./build-sdk.sh                                        # both ports: out/arm32, out/arm64
    ./build-sdk.sh arm64                                  # one
    DYNREC=0 NAME=dosbox-int ./build-sdk.sh               # without the recompiling core

DOSBox needs a C++ library newer than XP's headers have, so it is built with the SDK of PiXPSP1
(`build/make-xpsdk.sh` there, `obj/xp/sdk` of the build tree), not by `../build.sh`. SDL stays the library
`../build.sh` makes. `dxguid.lib` and `dinput.lib` are not in the SDK and come from the build tree.

## Running

`../nsis/make-installers.sh` makes an installer of it, with shortcuts and an "Open in DOSBox" entry in the menu of folders.

Put `dosbox.exe` and `dosbox.conf` in one directory and start DOSBox there. `README` is DOSBox's own manual.

- **Speed:** `core=auto` uses the interpreter for real-mode programs and the recompiler for protected-mode
  ones. `core=dynamic` uses the recompiler for everything.
- **Picture:** SDL draws through GDI. `set SDL_VIDEODRIVER=directx` takes DirectDraw; its full screen needs a
  display driver with video memory, and DOSBox ends without one.
- **Sound:** `dosbox.conf` has a larger sound buffer than DOSBox's default, which the kernel mixer needs.

Not in this build: `output=opengl`, screenshots and recording (libpng, zlib), the debugger, serial port
passthrough.

## Changes

| File | Change | Why |
|---|---|---|
| `src/platform/pixp/config.h` (new) | the configuration of the port | |
| `src/platform/pixp/compat.c` (new) | `sscanf`, `fprintf` and `environ` between `sdl.lib`, the SDK and msvcrt.dll | each side has its own idea of them |
| `src/cpu/core_dynrec/risc_armv8le.h`, `risc_armv4le-common.h` | `FlushInstructionCache` | a gcc builtin and a Linux system call before |
| `src/cpu/dyn_cache.h` | the start-up code of the recompiler is flushed too | it was run without ever being flushed |
| `src/gui/sdlmain.cpp` | the GDI driver of SDL by default | DirectDraw's full screen ended DOSBox |

The 32-bit recompiler makes ARM code while every image of the port is Thumb-2; the two call each other with
interworking branches, as Box86 in arm32.dll does.

## Test

`test/build.sh` makes `cputest.com`, a DOS program that hashes the results of arithmetic, shifts, strings, the
FPU, self-modifying code and paged 32-bit protected mode, a line for each. The lines must be the same on every
core. `cputest g` draws a picture, `cputest s` plays 440 Hz on the AdLib.

## Runs

In the emulator (QEMU: raspi3b for 32-bit ARM, virt for ARM64), 2027-01-01, on both ports:

- `cputest`: every line as in `test/expected.txt`, which DOSBox-X on a PC gives too, with `core=normal` and with
  `core=dynamic`. On ARM64 the recompiler did the timed work in 71 ticks, the interpreter in 537.
- The prompt, the keyboard, a mounted directory, floppy and CD images, mode 13h, full screen and back.
- On ARM64 the tone of `cputest s` came out at 440 Hz in the recording of the sound device. QEMU's Raspberry
  Pi plays no sound, so 32-bit ARM was not checked.
- On ARM64, DOSLFN 0.42 loads and stays resident.
- DOOM II (DOS/4GW 1.95), Descent (DOS/4GW 1.97), Quake 1.06 and a DJGPP program (both CWSDPMI): the DOS
  extenders start on both ports. DOOM II was played on ARM64 (walking, turning, firing, the menu; its sound is in the
  recording) and ran its demo on 32-bit ARM, Quake ran its demo there; Descent was taken to the first briefing.

Games are slow in the emulator: of each millisecond about 0.6 goes to the screen, the sound and the timers, and
`cycles=auto` leaves the game what remains (some 2000 cycles for DOOM II). `cycles=fixed` with a higher number
does not help, the time of DOS then falls behind.

Not tried: a real board, the joystick, IPX and the modem, MIDI.
