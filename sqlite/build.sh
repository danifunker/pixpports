#!/usr/bin/env bash
# build.sh [arm32] [arm64]: SQLite 3.55.0 for the ports of PiXPSP1: sqlite3.exe (the shell), sqlite3.dll, and the tools
# sqldiff.exe and sqlite3_rsync.exe. The source is fetched once and checked; clang and the libraries of ruststdwinnt4 build it
# (../common/nt4cc.sh). Output: out/<port>/SQLite/      CLEAN=1: from the beginning; CJ=6: compiles at once
set -euo pipefail
H="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; cd "$H"; . ../common/nt4cc.sh
A=sqlite-amalgamation-3550000 T=sqlite-src-3550000 Z=zlib-1.3.1 S=out/src
fetch out/dl/$A.zip https://www.sqlite.org/2026/$A.zip c3408626159420e3096ff78825648787eb92e3e1250ecbae1ea096cfeb1fd782
fetch out/dl/$T.zip https://www.sqlite.org/2026/$T.zip 253298b330bb5c78035db3334610b7aad3f03f92f6079a667ab22d58e3c91a8f
[ -z "${CLEAN:-}" ] || rm -rf $S out/arm32 out/arm64
if [ ! -f $S/.ready ]; then
    rm -rf $S; mkdir -p $S; unzip -q out/dl/$A.zip -d $S; unzip -q out/dl/$T.zip "$T/tool/*" "$T/ext/misc/*" -d $S
    for p in patches/*.diff; do [ ! -f "$p" ] || patch -d $S -p1 -s < "$p"; done; touch $S/.ready
fi
F="-DSQLITE_ENABLE_FTS4 -DSQLITE_ENABLE_FTS5 -DSQLITE_ENABLE_RTREE -DSQLITE_ENABLE_GEOPOLY -DSQLITE_ENABLE_MATH_FUNCTIONS -DSQLITE_ENABLE_DBPAGE_VTAB -DSQLITE_ENABLE_DBSTAT_VTAB
   -DSQLITE_ENABLE_STMTVTAB -DSQLITE_ENABLE_BYTECODE_VTAB -DSQLITE_ENABLE_EXPLAIN_COMMENTS -DSQLITE_ENABLE_COLUMN_METADATA -DSQLITE_ENABLE_SESSION -DSQLITE_ENABLE_PREUPDATE_HOOK -DSQLITE_DQS=0 -DSQLITE_DISABLE_INTRINSIC"
F=$(echo $F)
[ $# -gt 0 ] || set -- arm32 arm64
for port in "$@"; do
    nt4arch $port; O=$H/out/$port; D=$O/SQLite; mkdir -p $O/lib $D; unset FAILED
    # (clang has no __try for 32-bit ARM)
    [ $port = arm64 ] && N= || N="-DSQLITE_OMIT_SEH -DDONT_USE_SEH"
    B="-O2 -DNDEBUG -fno-strict-aliasing -ffp-contract=off -w -include $H/src/xpmath.h -I$H/src -I$H/../common/xp -I$H/../common/xp/wrap -I$S/$A -I$S/$T/ext/misc $F $N"
    cc_all $O/obj/lib "$B -DSQLITE_API=__declspec(dllexport)" $S/$A/sqlite3.c
    cc_all $O/obj/compat "$B" ../common/xp/xpcompat.c ../common/xp/c99.c src/xpmath.c; archive $O/lib/compat.lib $O/obj/compat
    cc_all $O/obj/zlib "-O2 -w -I../curl/out/src/$Z" ../curl/out/src/$Z/{adler32,compress,crc32,deflate,inffast,inflate,inftrees,trees,uncompr,zutil}.c; archive $O/lib/z.lib $O/obj/zlib
    cc_all $O/obj/shell "$B -DSHELL_CONSOLE -DSQLITE_HAVE_ZLIB -I../curl/out/src/$Z" $S/$A/shell.c $S/$A/sqlite3.c
    cc_all $O/obj/start "-O2 -w" ../python/src/wmain.c     # (wmain, for what has a wide one)
    cc_all $O/obj/tool "$B -DSHELL_CONSOLE" $S/$T/tool/{sqldiff,winmain}.c $S/$T/tool/sqlite3_rsync.c $S/$T/ext/misc/sqlite3_stdio.c
    cc_all $O/obj/plain "$B" $S/$A/sqlite3.c
    armrt $O; L="$O/lib/compat.lib -ladvapi32 -luser32 -lshell32 -lws2_32"
    link_exe $D/sqlite3.exe $ARMRT $O/obj/shell/*.obj $O/obj/start/*.obj $O/lib/z.lib $L
    for t in sqldiff sqlite3_rsync; do link_exe $D/$t.exe $ARMRT $O/obj/tool/*{$t,stdio,winmain}.obj $O/obj/start/*.obj $O/obj/plain/*.obj $L; done
    cc_all $O/obj/dll "-O2 -w" ../python/src/dllmain.c; link_exe $D/sqlite3.dll -Xlinker -dll $ARMRT $O/obj/dll/*.obj $O/obj/lib/*.obj $L
    cp $S/$A/{sqlite3.h,sqlite3ext.h} $D/; cp README.PIXP.md $D/
done
