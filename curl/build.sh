#!/usr/bin/env bash
# build.sh [arm32] [arm64]: curl 8.24.0 for the ports of PiXPSP1, with Mbed TLS 3.6.8 (TLS 1.2 and 1.3), nghttp2 (HTTP/2)
# and zlib, all in curl.exe. The sources are fetched once and checked. It is built by clang and the libraries of
# ruststdwinnt4 (its tools/x86/nt4-gcc: RUSTSTDWINNT4, default ../../ruststdwinnt4), which has the C99 functions that
# msvcrt.dll has not. Output: out/<port>/curl/ (the program and the certificates) and out/<port>/lib (the static
# libraries, for other ports; their headers are in out/src).      CLEAN=1: from the beginning; CJ=6: compiles at once
set -euo pipefail
H="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; cd "$H"; . ../common/nt4cc.sh
CURL=curl-8.24.0 MBED=mbedtls-3.6.8 NGH=nghttp2-1.72.0 Z=zlib-1.3.1
fetch out/dl/$CURL.tar.xz https://curl.se/download/$CURL.tar.xz fc2186817a3966cc99567da5d7284bcd5ed0538d654a634f666ebeeeebe4b174
fetch out/dl/$MBED.tar.bz2 https://github.com/Mbed-TLS/mbedtls/releases/download/$MBED/$MBED.tar.bz2 bc54b818e87f49c0b3281dd85d24adaede0e63b4e822e3fbd49c005a38b9595b
fetch out/dl/$NGH.tar.xz https://github.com/nghttp2/nghttp2/releases/download/v${NGH#*-}/$NGH.tar.xz 19c0d906518f5bdd83d15a682380c5feada51af719ba80060d0d8b770ee7ef6e
fetch out/dl/$Z.tar.xz https://github.com/madler/zlib/releases/download/v${Z#*-}/$Z.tar.xz 38ef96b8dfe510d42707d9c781877914792541133e1870841463bfa73f883e32
# (the certificates of Mozilla, which change: the newest, not checked against a hash kept here)
[ -f out/dl/cacert.pem ] || curl -fsSL -o out/dl/cacert.pem https://curl.se/ca/cacert.pem
S=out/src; [ -z "${CLEAN:-}" ] || rm -rf $S out/arm32/obj out/arm64/obj
if [ ! -f $S/.ready ]; then
    rm -rf $S; mkdir -p $S; for t in $CURL.tar.xz $MBED.tar.bz2 $NGH.tar.xz $Z.tar.xz; do tar xf out/dl/$t -C $S; done
    for p in patches/*.diff; do patch -d $S -p1 -s < "$p"; done; sed "s/@PACKAGE_VERSION@/${NGH#*-}/; s/@PACKAGE_VERSION_NUM@/0x014800/" $S/$NGH/lib/includes/nghttp2/nghttp2ver.h.in > $S/$NGH/lib/includes/nghttp2/nghttp2ver.h
    touch $S/.ready
fi
make_list() { sed -e ':a' -e '/\\$/N; s/\\\n//; ta' "$1" | sed -n "s/^$2 *= *//p" | tr -s ' ' '\n' | grep '\.c$'; }   # a list of an automake file
COMMON="-O2 -DNDEBUG -include $H/src/byteswap.h -include $H/../common/xp/xpcompat.h -I$H/../common/xp -I$H/src -w"
INC="-I$S/$MBED/include -I$S/$NGH/lib/includes -I$S/$Z -I$S/$CURL/include"
for port in "${@:-arm32 arm64}"; do for port in $port; do
    nt4arch $port; O=out/$port; mkdir -p $O/lib $O/curl; rm -f $O/.failed
    cc_all $O/obj/compat "$COMMON" ../common/xp/xpcompat.c
    cc_all $O/obj/z "$COMMON" $S/$Z/{adler32,compress,crc32,deflate,infback,inffast,inflate,inftrees,trees,uncompr,zutil}.c
    cc_all $O/obj/mbed "$COMMON $INC -DMBEDTLS_TEST_SW_INET_PTON -I$S/$MBED/library" $S/$MBED/library/*.c
    cc_all $O/obj/ngh2 "$COMMON $INC -DNGHTTP2_STATICLIB -DHAVE_TIME_H -DHAVE_GETTICKCOUNT64" $S/$NGH/lib/*.c
    C="$COMMON $INC -DHAVE_CONFIG_H -DCURL_STATICLIB -DNGHTTP2_STATICLIB -I$S/$CURL/lib -I$S/$CURL/src -DCONF=$(cat src/*.h ../common/xp/*.[ch] | cksum | cut -d" " -f1)"   # config.cksum: a change in src/ compiles all again
    for l in compat z mbed ngh2; do archive $O/lib/$l.lib $O/obj/$l; done
    cc_all $O/obj/lib "$C -DBUILDING_LIBCURL" $(find $S/$CURL/lib -name '*.c' | grep -vE 'dllmain|memdebug|amigaos|macos\.c')
    cc_all $O/obj/tool "$C" $(ls $S/$CURL/src/*.c $S/$CURL/src/toolx/*.c | grep -vE 'tool_vms|curlinfo')
    archive $O/lib/curl.lib $O/obj/lib
    armrt $O; link_exe $O/curl/curl.exe $ARMRT $O/obj/tool/*.obj $O/lib/{curl,mbed,ngh2,z,compat}.lib -lws2_32 -ladvapi32 -luser32
    cp out/dl/cacert.pem $O/curl/curl-ca-bundle.crt; cp $S/$CURL/COPYING $O/curl/COPYING.txt; cp README.PIXP.md $O/curl/
done; done
