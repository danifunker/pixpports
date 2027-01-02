# FFmpeg for PiXPSP1

FFmpeg 8.1.4 for both ports of PiXPSP1 (Windows XP SP1 on the Raspberry Pi), 32-bit ARM and ARM64: `ffmpeg.exe`, which converts,
cuts and joins video and sound, and `ffprobe.exe`, which says what a file is. An unofficial build, not from the FFmpeg
project. Licence: LGPL 3 or later (`COPYING.txt`), and those in `licenses/`.

It has every decoder, encoder and format FFmpeg has by itself, with its assembly for both processors, threads, and https with
TLS 1.3 (Mbed TLS). So it reads H.264, HEVC and VP9, and writes MPEG-4, AAC, FLAC and more; there is **no
H.264, HEVC or MP3 encoder** (those are separate libraries), no AV1 decoder in software, and no `ffplay`, which needs SDL 2.

For https, FFmpeg does not check certificates unless told to: `-tls_verify 1 -ca_file curl-ca-bundle.crt` (the file is curl's).

## Building

    ../curl/build.sh            # once: Mbed TLS and zlib
    ./build.sh                  # both ports: out/<port>/ffmpeg

It needs what [`../curl`](../curl/README.PIXP.md) needs. The source is fetched once and checked.

## Changes

`patches/01-windows-xp.diff`: a function called `close`, which the headers here have taken. `src/xpfix.h` and `crt/xp` of ruststdwinnt4:
functions and definitions of later Windows and of C99.

## Runs

In QEMU on both ports (2027-01-01), not on a real board: a made video with sound encoded to MP4 (MPEG-4 and AAC); frames generated and a
file decoded to the same bits as by FFmpeg on a PC, the sound within one step in 65536; an MP3 read over https, and a bad certificate refused
with `-tls_verify 1`. Not tried: most formats, and how fast a real Raspberry Pi is.
