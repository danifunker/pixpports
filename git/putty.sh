#!/usr/bin/env bash
# putty.sh arm32|arm64 (by build.sh): of PuTTY 0.83 what Git wants for SSH: plink, pscp, Pageant and PuTTYgen, by its own CMake files, to out/<port>/putty/
set -euo pipefail
H="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; cd "$H"; . ../common/nt4cc.sh; port=$1; V=0.83; nt4arch $port; O=$H/out/$port
fetch out/dl/putty-$V.tar.gz https://the.earth.li/~sgtatham/putty/$V/putty-$V.tar.gz 718777c13d63d0dff91fe03162bc2a05b4dfc8b0827634cd60b51cefdff631c6
if [ ! -f out/putty/.ready ]; then
    mkdir -p out/putty; tar xf out/dl/putty-$V.tar.gz -C out/putty --strip-components=1; for p in patches/putty-*.diff; do [ ! -f "$p" ] || patch -d out/putty -p1 -s < "$p"; done; touch out/putty/.ready
fi
cc_all $O/obj/pt "-O2 -w -I../common/xp" ../common/xp/{xpcompat,c99}.c src/wchars.c; cc_all $O/obj/win "-O2 -w" src/winstart.c; rm -f $O/win.lib; "$AR4" cr $O/win.lib $O/obj/win/*.obj; armrt $O; rm -f $O/pt.lib; "$AR4" cr $O/pt.lib $O/obj/pt/*.obj $ARMRT
RI=$(python3 -c "import sys; sys.path.insert(0, '$NT4/tools/x86'); import nt4cc; print(' '.join('-I' + d for d in nt4cc.system_includes()))")
mkdir -p $O/b $O/ulib; mkdir -p $O/obj/none; echo "int pixp_nothing;" > $O/obj/none/none.c; "$CC4" -c -o $O/obj/none/none.obj $O/obj/none/none.c; rm -f $O/ulib/uuid.lib; "$AR4" cr $O/ulib/uuid.lib $O/obj/none/none.obj; cd $O/b   # (uuid.lib: named by its makefiles, nothing of it is needed)
[ -f build.ninja ] || cmake -G Ninja $H/out/putty -DCMAKE_SYSTEM_NAME=Windows -DCMAKE_SYSTEM_PROCESSOR=$port -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER="$CC4" -DCMAKE_AR="$AR4" -DCMAKE_RANLIB="$NT4/tools/x86/nt4-ranlib" \
    -DCMAKE_RC_FLAGS="$RI" -DCMAKE_RC_COMPILER=$H/../busybox/windres.sh -DCMAKE_TRY_COMPILE_TARGET_TYPE=STATIC_LIBRARY -DCMAKE_C_STANDARD_LIBRARIES="$O/win.lib -Xlinker /manifest:no" -DPUTTY_SUBSYSTEM_VERSION=5.01 -DPUTTY_GSSAPI=OFF -DHAVE_CONPTY=OFF -DHAVE_DWMAPI_H=OFF \
    -DCMAKE_C_FLAGS="-fmacro-prefix-map=$H/out/putty/= -include $H/src/puttyxp.h -I$H/../common/xp -w" -DCMAKE_C_FLAGS_RELEASE="-O2 -DNDEBUG" -DCMAKE_EXE_LINKER_FLAGS="-L$O/ulib $O/pt.lib -Xlinker -nodefaultlib:uuid.lib" > cmake.log 2>&1 || { tail -30 cmake.log; exit 1; }
ninja -k 0 -j${CJ:-6} ${TARGET:-plink pscp pageant puttygen} > ninja.log 2>&1 || { grep -aE "error:|undefined|FAILED|ninja:" ninja.log | sort | uniq -c | sort -rn | cut -c1-230 | head -${ERRS:-40}; exit 1; }
mkdir -p $O/putty; for x in plink pscp pageant puttygen; do
    python3 "$NT4/tools/peinfo.py" $x.exe --defs "$NT4/imports/$NT4_ARCH" --system "Windows XP SP1" --max-version 5.1 > $x.pe 2>&1 || { echo "$x.exe:"; grep ERROR $x.pe; exit 1; }
    cp $x.exe $O/putty/; done; cp $H/out/putty/LICENCE $O/putty/LICENCE.txt; echo "OK   PuTTY ($port)"
