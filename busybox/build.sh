#!/usr/bin/env bash
# build.sh [arm32] [arm64]: busybox-w32 (github.com/rmyorston/busybox-w32, FRP-6354) for the ports of PiXPSP1: a shell
# with Bash's extensions, vi, less, grep, sed, awk, tar, ssl_client and 300 more in one busybox.exe. Built by clang and
# the libraries of ruststdwinnt4 (RUSTSTDWINNT4). Output: out/<port>/busybox/
set -euo pipefail
H="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; cd "$H"; . ../common/nt4cc.sh
T=FRP-6354-g5f09fb446; N=busybox-w32-$T
fetch out/dl/$N.tar.gz https://github.com/rmyorston/busybox-w32/archive/refs/tags/$T.tar.gz b076d55e4aca74d57d4e77c2ca77abc94dd4926f424fa752889414e1b68f6ebc
for port in "${@:-arm32 arm64}"; do for port in $port; do
    nt4arch $port; O=$H/out/$port; mkdir -p $O/busybox $O/obj; S=$O/src/$N; [ -z "${CLEAN:-}" ] || rm -rf $O/src
    # (its makefiles build among the sources: a copy for each port)
    if [ ! -f $S/.ready ]; then
        rm -rf $O/src; mkdir -p $O/src; tar xf out/dl/$N.tar.gz -C $O/src; for p in patches/*.diff; do patch -d $S -p1 -s < "$p"; done; touch $S/.ready
    fi
    cc_all $O/obj "-O2 -w -I../common/xp -Isrc" ../common/xp/{xpcompat,c99}.c src/getopt.c; cc_all $O/obj2 "-O2 -w -I../common/xp -Isrc -include src/xpfix.h -fno-builtin" src/mingwex.c; armrt $O/obj; rm -f $O/xp.lib; "$AR4" cr $O/xp.lib $O/obj/*.obj $O/obj2/*.obj
    case $port in arm64) C=mingw64a_defconfig D="-D__MINGW64__=1" ;; arm32) C=mingw32_defconfig D= ;; esac
    X="-include $H/src/xpfix.h -D__MINGW32__=1 $D -D__MINGW64_VERSION_MAJOR=8 -I$H/src -I$H/../common/xp -w -Werror=implicit-function-declaration -fasynchronous-unwind-tables -Os"    # (the tables: longjmp of the 32-bit port needs them; not BusyBox's -Oz, with which clang 18 makes wrong frames for that port)
    # Off: the manifest for UTF-8 (Windows 10), drop (lowers an administrator's rights: Vista), and the TLS and hashes of
    # Windows (XP's are too old: BusyBox has its own)
    [ $S/.ready -nt src/xpfix.h -a $S/.ready -nt ../common/xp/setjmp.h -a $S/.ready -nt build.sh ] || { find $S -name '*.o' -delete; touch $S/.ready; }     # (its makefiles do not see this header)
    ( cd $S; make HOSTCC=gcc $C > /dev/null 2>&1
      sed -i -E 's/^(CONFIG_(FEATURE_UTF8_MANIFEST|FEATURE_FAIL_IF_UTF8_MANIFEST_UNSUPPORTED|DROP|CDROP|PDROP|SUW32|FEATURE_TLS_SCHANNEL|FEATURE_USE_CNG_API))=y/# \1 is not set/' .config
      sed -i "s|^CONFIG_EXTRA_CFLAGS=.*|CONFIG_EXTRA_CFLAGS=\"$X\"|; s|^CONFIG_CROSS_COMPILER_PREFIX=.*|CONFIG_CROSS_COMPILER_PREFIX=\"\"|" .config
      make HOSTCC=gcc oldconfig < <(yes "" 2> /dev/null) > /dev/null 2>&1
      make -k -j${CJ:-8} CC="$CC4" HOSTCC=gcc AR="$AR4" WINDRES="$H/windres.sh" SKIP_STRIP=y > $O/make.log 2>&1 || true )
    # (its own link wants GNU's ld: this one is with all its objects)
    ! grep -aE "^[^ ]+\.[chS]:[0-9]+:[0-9]+: (fatal )?error:" $O/make.log | cut -c1-200 | sort -u | head -${ERRS:-40} | grep . || exit 1
    link_exe $O/busybox/busybox.exe $(find $S -name '*.o' ! -name 'built-in.o' ! -name 'busybox*' ! -path '*/scripts/*' ! -path '*/testsuite/*' ! -path '*/applets/usage*' | sort) $ARMRT $O/xp.lib -lws2_32 -ladvapi32 -luser32 -lshell32 -lole32 -Xlinker -wrap:__getmainargs
    cp $S/LICENSE $O/busybox/LICENSE.txt; cp README.PIXP.md $O/busybox/
done; done
