#!/usr/bin/env bash
# build.sh [arm32] [arm64]: Aura for the ports of PiXPSP1, from the Windows port of GenSayer's fork (branch win32), by clang
# and the libraries of ruststdwinnt4, as ../curl. Output: out/<port>/Aura/      CLEAN=1: from the beginning; CJ=6: compiles at once
set -euo pipefail
H="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; cd "$H"; . ../common/nt4cc.sh
COMMIT=25b7eb7 S=out/src/aura; [ -z "${CLEAN:-}" ] || rm -rf out/src out/gen out/arm32/obj out/arm64/obj
[ -d out/dl/aura ] || git clone -q --branch win32 https://github.com/GenSayer/aura.git out/dl/aura
if [ ! -f out/src/.ready ]; then
    rm -rf out/src; mkdir -p $S; git -C out/dl/aura archive $COMMIT | tar x -C $S
    for p in patches/*.diff; do [ ! -f "$p" ] || patch -d $S -p1 -s < "$p"; done; touch out/src/.ready
fi
Q=$S/third_party/quickjs M=$S/third_party/mbedtls P=$S/third_party/mbedtls/tf-psa-crypto G=out/gen W=$S/src/platform/win32
if [ ! -f $G/.ready ]; then     # what the build of Aura makes first: its JavaScript as bytecode, and the files with #embed
    mkdir -p $G; gcc -O1 -w -funsigned-char -fno-strict-aliasing -D_GNU_SOURCE -I$Q -o $G/jsprelude $S/tools/jsprelude/jsprelude.c $Q/{dtoa,libregexp,libunicode,quickjs}.c -lm
    js() { local o=$1; shift; $G/jsprelude -o $G/$o.bc $(printf "$S/src/js/%s.js " "$@"); }
    js prelude prelude prelude_{dom,html,window,web,net,lazy,workers,obs}; js prelude_worker prelude prelude_{web,net,worker}
    for m in intl streams eventsource subtle range cssom canvas idb urlpattern; do js $m $m; done
    python3 embed.py $S/src/js/prelude.c $S/src/js/prelude_x.c $G; python3 embed.py $S/src/browser/page_doc.c $S/src/browser/page_doc_x.c $S/assets/icon/kookaburra
    printf '#define AU_BUILD_COMMIT "%s"\n#define AU_BUILD_DATE "2026-12-22"\n' $COMMIT > $G/au_build.h
    printf '#define AU_JS_ENGINE_STAMP "%s"\n' "$(cat $Q/*.[ch] | sha256sum | cut -c1-32)" > $G/stamp.h
    V=$(sed -n 's/.*define AU_VERSION "\([0-9.]*\).*/\1/p' $S/src/browser/credits.h); IFS=. read -r a b c <<< "$V"
    sed "s|@AURA_V1@|$a|g; s|@AURA_V2@|$b|g; s|@AURA_V3@|$c|g; s|@AURA_VERSION@|$V|g; s|@AURA_RC_DIR@|$H/$W|g" $W/aura.rc.in > $G/aura.rc; touch $G/.ready
fi
not() { grep -vE "/($1)\.c$"; }
UNUSED=$(sed -n '/^set(AURA_MBEDTLS_UNUSED/,/)/p' $S/third_party/mbedtls.cmake | tr -d ')' | sed 's/set(AURA_MBEDTLS_UNUSED//' | tr -s ' \n' '|' | sed 's/^|//; s/|$//')
LONG='fontset|sfnt|fontpage|fontindex|fontalias|fallback|fontvar|colr|gsub|text'; LONGB='browser|history|bookmarks|prefs|downloads|favicon|bench|script_hints|script_cache'
COMMON="-O2 -DNDEBUG -include $H/src/xpfix.h -I$H/src -I$H/../common/xp -w -ffp-contract=off"
MI="-I$S/third_party/mbedtls-config -I$M/include -I$P/include -I$P/drivers/builtin/include -DAURA_MBEDTLS_SERVER"
MP="-I$M/library -I$P/core -I$P/dispatch -I$P/extras -I$P/platform -I$P/utilities -I$P/drivers/builtin/src"
for port in "${@:-arm32 arm64}"; do for port in $port; do
    nt4arch $port; O=out/$port; mkdir -p $O/lib $O/Aura
    cc_all $O/obj/qjs "$COMMON -funsigned-char -fno-strict-aliasing -D_GNU_SOURCE -DAURA_QJS_NO_THREADS -DJS_NO_ATOMICS" $Q/{dtoa,libregexp,libunicode,quickjs}.c
    cc_all $O/obj/mbed "$COMMON $MI $MP -DMBEDTLS_TEST_SW_INET_PTON" $(ls $M/library/*.c $P/{core,extras,platform,utilities,drivers/builtin/src}/*.c | not "$UNUSED|mbedtls_config|tf_psa_crypto_config")
    E="$COMMON $MI -I$S/src -I$Q -I$G -DAU_UA_KIND=4 -include $H/$G/stamp.h"
    ALL=$(find $S/src -name '*.c' | grep -v /platform/ | not 'prelude|page_doc')
    L=$(echo "$ALL" | grep -E "/src/net/|/src/paint/($LONG)\.c|/src/browser/($LONGB)\.c"); I=$(echo "$ALL" | grep -E "/src/(core|codec|url)/[^/]*\.c")
    cc_all $O/obj/long "$E -DAU_HEAP_ZONE=1" $L; cc_all $O/obj/inherit "$E -DAU_HEAP_ZONE_INHERIT" $I
    cc_all $O/obj/engine "$E" $(echo "$ALL" | grep -vxF "$L" | grep -vxF "$I")
    cc_all $O/obj/win "$E -I$W -DAU_HEAP_ZONE=1" $(ls $W/*.c | not posix_win) $S/src/platform/posix/fontdir_posix.c
    cc_all $O/obj/compat "$COMMON" $(ls src/*.c ../common/xp/c99.c 2> /dev/null)
    for l in qjs mbed long inherit engine compat; do archive $O/lib/$l.lib $O/obj/$l; done
    "$NT4_RC" -no-preprocess -fo $O/obj/aura.res $G/aura.rc > $O/rc.log 2>&1 || { cat $O/rc.log; exit 1; }
    armrt $O; link_exe $O/Aura/Aura.exe $ARMRT $O/obj/win/*.obj $O/obj/aura.res $O/lib/{engine,long,inherit,qjs,mbed,compat}.lib -lwsock32 -lcomctl32 -lcomdlg32 -lshell32 -lgdi32 -luser32 -ladvapi32 -Xlinker -stack:2097152
    llvm-objcopy-18 --subsystem windows:5.1 $O/Aura/Aura.exe    # (nt4-gcc links for the console)
    rm -rf $O/Aura/assets; mkdir -p $O/Aura/assets; cp -r $S/assets/fonts $S/assets/net $O/Aura/assets/; cp $S/LICENSE $O/Aura/COPYING.txt; cp README.PIXP.md $O/Aura/
done; done
