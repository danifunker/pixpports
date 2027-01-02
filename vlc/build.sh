#!/usr/bin/env bash
# build.sh [arm32] [arm64]: VLC 3.0.22 for the ports of PiXPSP1, by clang and the libraries of ruststdwinnt4, as ../curl, with the
# FFmpeg of ffmpeg.sh. Output: out/<port>/VLC/       KEEP=true: on past what fails
set -euo pipefail
H="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; cd "$H"; . ../common/nt4cc.sh
N=vlc-3.0.22 S=out/src/vlc-3.0.22
fetch out/dl/$N.tar.xz https://download.videolan.org/pub/videolan/vlc/3.0.22/$N.tar.xz e2cc1cf0ae0902a09da5a37c249a8a4e4b5ec4dc095443b8e1493c6a7cc138ea
D=libdvbpsi-1.3.3 F=freetype-2.13.1
fetch out/dl/$D.tar.bz2 https://download.videolan.org/pub/libdvbpsi/1.3.3/$D.tar.bz2 02b5998bcf289cdfbd8757bedd5987e681309b0a25b3ffe6cebae599f7a00112
fetch out/dl/$F.tar.xz https://download.savannah.gnu.org/releases/freetype/$F.tar.xz ea67e3b019b1104d1667aa274f5dc307d8cbd606b399bc32df308a77f1a564bf
[ -z "${CLEAN:-}" ] || rm -rf out/src out/arm32/obj out/arm64/obj
if [ ! -f out/src/.ready ]; then
    rm -rf out/src; mkdir -p out/src; for t in $N.tar.xz $D.tar.bz2 $F.tar.xz; do tar xf out/dl/$t -C out/src; done; for p in dvbpsi_packet_push-compute-sizes dvbpsi_packet_push-check-adaptation dvbpsi_packet_push-check-section-pointers dvbpsi_packet_push-check-section-length; do patch -d out/src/$D -p1 -s < $S/contrib/src/dvbpsi/000?-$p*.patch; done; for p in patches/vlc-*.diff; do [ ! -f "$p" ] || patch -d $S -p1 -s < "$p"; done; touch out/src/.ready
fi
B="-O2 -DNDEBUG -fno-strict-aliasing -ffp-contract=off -DHAVE_CONFIG_H -include $H/src/xpvlc.h -I$H/src -I$S/include -I$H/../common/xp -I$H/../common/xp/wrap -w"
COMPAT="$(printf "$S/compat/%s.c " asprintf vasprintf strcasestr strndup strlcpy strsep strtok_r strverscmp strnstr memrchr getdelim ffsll tdestroy tfind lfind nrand48 timegm timespec_get gettimeofday fsync dirfd fdopendir setenv aligned_alloc poll recvmsg sendmsg flockfile pathconf)"
core() { sed -n '/^libvlccore_la_SOURCES = /,/^libvlccore_la_LIBADD/p' $S/src/Makefile.am | grep -oE '[a-z0-9_/-]+\.c\b' | sed "s#^#$S/src/#"; printf "$S/src/%s.c " stream_output/{sap,sdp,stream_output} input/{vlm,vlm_event,vlmshell}; printf "$S/src/win32/%s.c " dirs error filesystem netconf plugin rand specific thread winsock timer; }
G=out/gen; mkdir -p $G; [ -f $G/fourcc_tables.h ] || { gcc -w -o $G/fourcc_gen -I$S/src -I$S/include $S/src/misc/fourcc_gen.c; $G/fourcc_gen > $G/fourcc_tables.h; }
plugin() { # NAME DIRECTORY FLAGS LIBRARIES SOURCES: plugins/DIRECTORY/libNAME_plugin.dll
    local d=$A/plugins/$2 f l; mkdir -p $d; eval "f=\"$3\" l=\"$4\""
    cc_all $O/obj/m/$1 "$B -D__PLUGIN__ -DMODULE_STRING=\"$1\" -DMODULE_NAME_IS_$1 $f -I$S/modules -I$S/modules/$2 $([[ $5 != *.cpp* ]] || echo "-I$H/src/cxx -fno-exceptions -fno-rtti -Drestrict=__restrict")" $5
    link_exe $d/lib$1_plugin.dll -Xlinker -dll -Xlinker -implib:$O/obj/m/$1/imp.lib $ARMRT $O/obj/dll/*.obj $O/obj/m/$1/*.obj $O/lib/vlccore.lib $l $SYS
}
for port in "${@:-arm32 arm64}"; do for port in $port; do
    nt4arch $port; O=out/$port; A=$O/VLC; mkdir -p $O/obj $O/lib $A/plugins; armrt $O
    cc_all $O/obj/vcompat "$B" $COMPAT src/xpvlc.c src/iconv.c; archive $O/lib/vcompat.lib $O/obj/vcompat; cc_all $O/obj/dll "$B" ../python/src/dllmain.c
    cc_all $O/obj/core "$B -D__LIBVLC__ -DMODULE_STRING=\"core\" -DLOCALEDIR=\"locale\" -DPKGDATADIR=\"share\" -DPKGLIBDIR=\"lib\" -I$S/src -I$G" $(core)
    { echo "LIBRARY libvlccore.dll"; echo EXPORTS; grep -E '^[a-zA-Z_]' $S/src/libvlccore.sym; } > $O/obj/core.def
    SYS="$O/lib/vcompat.lib $O/lib/xpcompat.lib -lws2_32 -ladvapi32 -luser32 -lshell32 -lole32 -lwinmm -lgdi32"
    DEFS=$O/obj/defs; mkdir -p $DEFS; cp $NT4/imports/xp-${NT4_ARCH#xp-}/*.def $DEFS/
    link_exe $A/libvlccore.dll -Xlinker -dll -Xlinker -def:$O/obj/core.def -Xlinker -implib:$O/lib/vlccore.lib $ARMRT $O/obj/dll/*.obj $O/obj/core/*.obj $SYS
    { echo "LIBRARY libvlccore.dll"; sed "1d; 3,\$s/^/    /" $O/obj/core.def; } > $DEFS/libvlccore.def
    m=arm64; [ $port = arm64 ] || m=arm ; llvm-lib-18 /nologo /machine:$m /def:$DEFS/libvlccore.def /out:$O/lib/vlccore.lib    # (import libraries of DLLs of Windows that the tools have none of)
    for d in "shlwapi PathIsNetworkPathW" "dsound DirectSoundCreate DirectSoundEnumerateW" "usp10 ScriptItemize ScriptShape ScriptFreeCache ScriptGetProperties ScriptGetCMap ScriptStringAnalyse ScriptStringOut ScriptStringFree"; do set -- $d; { echo "LIBRARY $1.dll"; echo EXPORTS; printf '    %s\n' "${@:2}"; } > $DEFS/$1.def; llvm-lib-18 /nologo /machine:$m /def:$DEFS/$1.def /out:$O/lib/$1.lib; done
    # (small libraries of others: streams of television, and letters)
    cc_all $O/obj/dvbpsi "$B -DHAVE_CONFIG_H -I$H/src -I$S/../$D/src -I$S/../$D/src/tables -I$S/../$D/src/descriptors" $(find $S/../$D/src -name '*.c'); archive $O/lib/dvbpsi.lib $O/obj/dvbpsi
    mkdir -p $G/dvbpsi; cp -u $S/../$D/src/*.h $S/../$D/src/tables/*.h $S/../$D/src/descriptors/*.h $G/dvbpsi/; cp -ru $S/../$D/src/descriptors/types $G/dvbpsi/
    FT=$S/../$F; cc_all $O/obj/freetype "-O2 -w -include nt4c99.h -DFT2_BUILD_LIBRARY -DNDEBUG -I$FT/include" $FT/src/{base/ftsystem,base/ftinit,base/ftdebug,base/ftbase,base/ftbbox,base/ftbitmap,base/ftglyph,base/ftmm,base/ftstroke,base/ftsynth,base/fttype1,base/ftwinfnt,autofit/autofit,bdf/bdf,cff/cff,cid/type1cid,pcf/pcf,pfr/pfr,psaux/psaux,pshinter/pshinter,psnames/psnames,raster/raster,sdf/sdf,sfnt/sfnt,smooth/smooth,svg/svg,truetype/truetype,type1/type1,type42/type42,winfonts/winfnt,gzip/ftgzip,lzw/ftlzw}.c; archive $O/lib/freetype.lib $O/obj/freetype
    Z=$(echo $H/../curl/out/src/zlib-*/); cp $H/../curl/out/$port/lib/z.lib $O/lib/z.lib
    [ -f out/$port/ff/libavutil/libavutil.a ] || ./ffmpeg.sh $port
    FF=$H/out/$port/ff FFS=$H/out/ffsrc/ffmpeg-4.4.5; FFLIBS="$(printf "$FF/lib%s.a " avformat/libavformat avcodec/libavcodec swresample/libswresample swscale/libswscale avutil/libavutil)"
    rm -f $O/failed; while IFS='|' read -r n d f l src; do     # (as many at once as CJ)
        while [ $(jobs -rp | wc -l) -ge ${CJ:-6} ]; do wait -n || true; done
        ( CJ=2; ( plugin "$n" "$d" "$f" "$l" "$src" ) > $O/obj/$n.out 2>&1 < /dev/null || { echo "== $n"; cat $O/obj/$n.out; } >> $O/failed ) &
    done < <(python3 plugins.py $S); wait
    echo "$(find $A/plugins -name '*.dll' | wc -l) plugins"; [ ! -s $O/failed ] || { cat $O/failed; ${KEEP:-exit 1}; }
    # libvlc.dll, and the program
    cc_all $O/obj/lib "$B -D__LIBVLC__ -DMODULE_STRING=\"libvlc\" -I$S/lib" $S/lib/{core,dialog,renderer_discoverer,error,log,playlist,vlm,video,audio,event,media,media_player,media_list,media_list_player,media_library,media_discoverer}.c
    { echo "LIBRARY libvlc.dll"; echo EXPORTS; grep -E '^[a-zA-Z_]' $S/lib/libvlc.sym | sed 's/^/    /'; } > $DEFS/libvlc.def
    link_exe $A/libvlc.dll -Xlinker -dll -Xlinker -def:$DEFS/libvlc.def -Xlinker -implib:$O/lib/vlc.lib $ARMRT $O/obj/dll/*.obj $O/obj/lib/*.obj $O/lib/vlccore.lib $SYS
    cc_all $O/obj/vlc "$B -DMODULE_STRING=\"main\"" src/main.c
    printf '1 ICON "%s/share/icons/vlc.ico"\n1 24 "src/vlc.manifest"\n' $S > $O/vlc.rc; "$NT4_RC" /nologo /FO $O/vlc.res $O/vlc.rc
    link_exe $A/vlc.exe $ARMRT $O/vlc.res $O/obj/vlc/*.obj $O/lib/vlc.lib $O/lib/vlccore.lib $SYS; llvm-objcopy-18 --subsystem windows:5.1 $A/vlc.exe    # (nt4-gcc links for the console)
    cp $S/COPYING $A/COPYING.txt; cp $S/AUTHORS $A/AUTHORS.txt; cp README.PIXP.md $A/
done; done
