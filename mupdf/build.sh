#!/usr/bin/env bash
# build.sh [arm32] [arm64]: MuPDF 1.28.7 for the ports of PiXPSP1: the viewer of its platform/x11 for Windows, mupdf.exe,
# and the tool mutool.exe, for PDF, XPS, comic books and images (not EPUB and HTML: their fonts' shaping is C++).
# Built by clang and the libraries of ruststdwinnt4 (RUSTSTDWINNT4). Output: out/<port>/MuPDF/
set -euo pipefail
H="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; cd "$H"; . ../common/nt4cc.sh
V=1.28.7; N=mupdf-$V-source
fetch out/dl/$N.tar.gz https://casper.mupdf.com/downloads/archive/$N.tar.gz 4052527c5064dc15033f8c2d842665afd409be520c9f52945ef703e5dec9d3ea
S=out/src/$N; [ -z "${CLEAN:-}" ] || rm -rf out/src out/arm32/obj out/arm64/obj
if [ ! -f $S/.ready ]; then
    rm -rf out/src; mkdir -p out/src; tar xf out/dl/$N.tar.gz -C out/src
    for p in patches/*.diff; do [ ! -f "$p" ] || patch -d $S -p1 -s < "$p"; done
    touch $S/.ready
fi
# (the fonts that go in: those of PDF itself and one for Chinese, Japanese and Korean, not the 20 MB for every script)
X="-DNDEBUG -DTOFU -DTOFU_CJK_EXT -include $H/src/xpfix.h -I$H/../common/xp -w"
# (as html=no has it for the library)
NOHTML="$(printf -- "-DFZ_ENABLE_%s=0 " HTML_ENGINE HTML EPUB FB2 MD MOBI OFFICE TXT DOCX_OUTPUT BARCODE BROTLI)"
OPT="build=release OS=pixp html=no mujs=yes xps=yes svg=yes extract=no tesseract=no barcode=no brotli=no archive=no HAVE_OBJCOPY=no HAVE_GLUT=no HAVE_X11=no HAVE_CURL=no HAVE_LIBCRYPTO=no HAVE_PTHREAD=no HAVE_WINDRES=no"
for port in "${@:-arm32 arm64}"; do for port in $port; do
    nt4arch $port; O=$H/out/$port; mkdir -p $O/obj $O/MuPDF; T=$O/obj/make
    # (its makefiles do not see these headers: a change of them compiles all again)
    [ -z "$(find src ../common/xp -name '*.h' -newer $O/obj/.headers 2>&1)" ] || { rm -rf $O/obj/make; mkdir -p $O/obj; touch $O/obj/.headers; }
    make -k -C $S -j ${CJ:-6} $OPT OUT=$T CC="$CC4" CXX="$CC4" AR="$AR4" RANLIB=true LD=false XCFLAGS="$X" $T/libmupdf.a $T/libmupdf-third.a > $O/make.log 2>&1 || { grep -E "error|\*\*\*" $O/make.log | head -${ERRS:-30}; exit 1; }
    cc_all $O/obj/app "-O2 $X $NOHTML -I$S/include -I$S/thirdparty/mujs" $S/platform/x11/{win_main,pdfapp}.c src/main.c
    # (without "mutool run", JavaScript over all of the library, HTML too)
    cc_all $O/obj/tool "-O2 $X $NOHTML -DFZ_ENABLE_JS=0 -I$S/include -I$S/thirdparty/mujs -I$S/thirdparty/zlib" $(ls $S/source/tools/*.c | grep -vE "/(muraster|murun)\.c") $S/source/helpers/mu-threads/mu-threads.c $S/source/helpers/pkcs7/pkcs7-openssl.c src/toolmain.c
    cc_all $O/obj/compat "-O2 -I$H/../common/xp -w" ../common/xp/{xpcompat,c99}.c
    "$NT4_RC" -I$S/platform/x11 -I$(dirname $CC4)/../../target/winsdk-ci -fo $O/obj/win_res.res $S/platform/x11/win_res.rc > $O/rc.log 2>&1 || { cat $O/rc.log; exit 1; }
    armrt $O/obj; L="$T/libmupdf.a $T/libmupdf-third.a $O/obj/compat/*.obj"
    link_exe $O/MuPDF/mupdf.exe $O/obj/app/*.obj $O/obj/win_res.res $ARMRT $L -lgdi32 -lcomdlg32 -luser32 -ladvapi32 -lshell32 -lws2_32 -Xlinker -nodefaultlib:uuid.lib
    llvm-objcopy-18 --subsystem windows:5.1 $O/MuPDF/mupdf.exe    # (nt4-gcc links for the console; this one has windows)
    link_exe $O/MuPDF/mutool.exe $O/obj/tool/*.obj $ARMRT $L -ladvapi32 -lws2_32 -luser32 -lshell32 -Xlinker -nodefaultlib:uuid.lib -Xlinker -entry:mainCRTStartup
    cp $S/COPYING $O/MuPDF/COPYING.txt; cp README.PIXP.md $O/MuPDF/
done; done
