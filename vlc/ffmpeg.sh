#!/usr/bin/env bash
# ffmpeg.sh arm32|arm64: the FFmpeg that VLC 3.0 is written for (4.4.5, with VideoLAN's patches), as static libraries for build.sh.
# Output: out/<port>/ff/ (lib*/lib*.a, config.h)
set -euo pipefail
H="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; cd "$H"; . ../common/nt4cc.sh
V=4.4.5; N=ffmpeg-$V; X=$H/out/src/vlc-3.0.22/contrib/src/ffmpeg; port=$1
fetch out/dl/$N.tar.xz https://ffmpeg.org/releases/$N.tar.xz f9514e0d3515aee5a271283df71636e1d1ff7274b15853bcd84e144be416ab07
S=$H/out/ffsrc/$N
if [ ! -f $S/.ready ]; then
    rm -rf out/ffsrc; mkdir -p out/ffsrc; tar xf out/dl/$N.tar.xz -C out/ffsrc
    for p in $(sed -n 's/.*APPLY.*ffmpeg\/\(.*\.patch\).*/\1/p' $X/rules.mak); do
        case $p in armv7_fixup*|libav_gsm*|*MAX_PATH*|*av_cal.patch) ;; *) patch -d $S -p1 -s < $X/$p ;; esac; done
    for p in patches/ffmpeg-*.diff; do [ ! -f "$p" ] || patch -d $S -p1 -s < "$p"; done
    touch $S/.ready
fi
nt4arch $port; O=$H/out/$port; mkdir -p $O/ff $O/lib
cc_all $O/obj/compat "-O2 -I$H/../common/xp -w" ../common/xp/{xpcompat,c99}.c; archive $O/lib/xpcompat.lib $O/obj/compat; cp $O/lib/xpcompat.lib $O/lib/bcrypt.lib
case $port in arm32) A="--arch=arm --cpu=armv7-a" ;; arm64) A="--arch=aarch64" ;; esac
Z=$(echo $H/../curl/out/src/zlib-*/); cp $H/../curl/out/$port/lib/z.lib $O/lib/z.lib      # (of ../curl)
cd $O/ff
[ -f config.h ] || $S/configure --enable-cross-compile --target-os=mingw32 $A --cc="$CC4" --ar="$AR4" --ranlib="$NT4/tools/x86/nt4-ranlib" --nm="${LLVM_NM:-llvm-nm-18}" --disable-stripping --host-cc=gcc \
    --extra-cflags="-include $H/../ffmpeg/src/xpfix.h -I$H/../common/xp/wrap -I$H/../common/xp -I$Z -w" --extra-ldflags="-L$O/lib" --extra-libs="-lxpcompat -lws2_32 -ladvapi32 -luser32" \
    --disable-debug --disable-doc --disable-programs --disable-schannel --disable-encoder=vorbis --disable-decoder=opus --disable-encoder=opus --disable-decoder=libaom_av1 --disable-bsfs --enable-bsf=vp9_superframe \
    --disable-devices --disable-avdevice --disable-avfilter --disable-filters --disable-protocol=concat --disable-muxers --enable-muxer=avi,mp4,mov,matroska,mpegts,asf,ogg,wav,mp3 --disable-d3d11va --disable-dxva2 --disable-mediafoundation \
    --enable-w32threads --disable-bzlib --enable-zlib --disable-lzma --disable-iconv --enable-decoder=opus > $O/ff.log 2>&1 || { tail -20 $O/ff.log; exit 1; }
grep -q 'see ffmpeg.sh' config.h || sed -i 's/^#define FFMPEG_CONFIGURATION .*/#define FFMPEG_CONFIGURATION "see ffmpeg.sh of pixpports"/' config.h      # (it would name the directories of the PC)
make -k -j ${CJ:-8} > $O/ffmake.log 2>&1 || { grep -E "error|\*\*\*" $O/ffmake.log | head -${ERRS:-30}; exit 1; }
ls -l $O/ff/lib*/lib*.a | awk '{print "OK  ", $5, $9}'
