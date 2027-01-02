#!/usr/bin/env bash
# build.sh [arm32] [arm64]: FFmpeg 8.1.4 for the ports of PiXPSP1: ffmpeg.exe and ffprobe.exe, with zlib and the TLS of
# ../curl (build that first). Built by clang and the libraries of ruststdwinnt4 (RUSTSTDWINNT4). Output: out/<port>/ffmpeg/
set -euo pipefail
H="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; cd "$H"; . ../common/nt4cc.sh
V=8.1.4; N=ffmpeg-$V
fetch out/dl/$N.tar.xz https://ffmpeg.org/releases/$N.tar.xz 8155bdaf6640bfcec206d543a152832d1737a225eb64edf7d9e4f912f0f04bac
S=$H/out/src/$N; [ -z "${CLEAN:-}" ] || rm -rf out/src out/arm32/obj out/arm64/obj
if [ ! -f $S/.ready ]; then
    rm -rf out/src; mkdir -p out/src; tar xf out/dl/$N.tar.xz -C out/src
    for p in patches/*.diff; do [ ! -f "$p" ] || patch -d $S -p1 -s < "$p"; done
    touch $S/.ready
fi
for port in "${@:-arm32 arm64}"; do for port in $port; do
    nt4arch $port; O=$H/out/$port; mkdir -p $O/obj $O/lib $O/ffmpeg; C=$H/../curl/out
    cc_all $O/obj/compat "-O2 -I$H/../common/xp -w" ../common/xp/{xpcompat,c99}.c; armrt $O/obj/compat
    [ -z "$(find $O/obj/compat -name '*.obj' -newer $O/lib/xpcompat.lib 2>&1)" ] || { rm -f $O/lib/xpcompat.lib; "$AR4" cr $O/lib/xpcompat.lib $O/obj/compat/*.obj; }
    cp $O/lib/xpcompat.lib $O/lib/bcrypt.lib; cp $C/$port/lib/z.lib $O/lib/z.lib; for l in mbedtls mbedx509 mbedcrypto; do cp $C/$port/lib/mbed.lib $O/lib/$l.lib; done
    case $port in arm32) A="--arch=arm --cpu=armv7-a" ;; arm64) A="--arch=aarch64" ;; esac
    cd $O/obj
    [ -f config.h ] || $S/configure --enable-cross-compile --target-os=mingw32 $A --cc="$CC4" --ar="$AR4" --ranlib="$NT4/tools/x86/nt4-ranlib" --nm="${LLVM_NM:-llvm-nm-18}" --disable-stripping --host-cc=gcc \
        --extra-cflags="-include $H/src/xpfix.h -I$H/../common/xp/wrap -I$H/../common/xp -I$(echo $C/src/zlib-*) -I$(echo $C/src/mbedtls-*)/include -w" \
        --extra-ldflags="-L$O/lib" --extra-libs="-lxpcompat -lws2_32 -ladvapi32 -luser32" \
        --disable-debug --disable-doc --disable-schannel --enable-zlib --enable-version3 --enable-mbedtls --enable-w32threads --disable-ffplay > $O/configure.log 2>&1 || { tail -20 $O/configure.log; exit 1; }
    # (what "ffmpeg -version" shows, without the folders of this machine)
    grep -q 'CONFIGURATION "pixpports' config.h || sed -i 's/^#define FFMPEG_CONFIGURATION .*/#define FFMPEG_CONFIGURATION "pixpports, for Windows XP SP1: --enable-version3 --enable-mbedtls --enable-zlib"/' config.h
    for e in ffmpeg ffprobe; do [ $e.exe -nt $O/lib/xpcompat.lib ] || rm -f $e.exe ${e}_g.exe; done    # (its makefiles do not see that library)
    make -k -j ${CJ:-8} > $O/make.log 2>&1 || { grep -E "error|\*\*\*" $O/make.log | head -${ERRS:-30}; exit 1; }
    cd "$H"
    for e in ffmpeg ffprobe; do
        cp $O/obj/$e.exe $O/ffmpeg/
        python3 "$NT4/tools/peinfo.py" $O/ffmpeg/$e.exe --defs $NT4/imports/$NT4_ARCH --system "Windows XP SP1" --max-version 5.1 > $O/$e.pe || { grep ERROR $O/$e.pe; exit 1; }
        echo "OK   $(stat -c %s $O/ffmpeg/$e.exe) bytes, out/$port/ffmpeg/$e.exe"
    done
    cp $S/COPYING.LGPLv3 $O/ffmpeg/COPYING.txt; cp README.PIXP.md $O/ffmpeg/
done; done
