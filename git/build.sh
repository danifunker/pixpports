#!/usr/bin/env bash
# build.sh [arm32] [arm64]: Git 2.98.0 for the ports of PiXPSP1, with curl, Mbed TLS and zlib of ../curl (build it first), and a folder like that of
# Git for Windows round it: BusyBox (../busybox) for the shell and its tools, plink and puttygen of PuTTY for SSH.
# Built by clang and the libraries of ruststdwinnt4 (RUSTSTDWINNT4).   Output: out/<port>/Git/      CLEAN=1: from the beginning
set -euo pipefail
H="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; cd "$H"; . ../common/nt4cc.sh; V=2.98.0
fetch out/dl/git-$V.tar.xz https://mirrors.edge.kernel.org/pub/software/scm/git/git-$V.tar.xz e47d8a27b093a7f1c3bb7dd0b11af9a9f187b14b62349033f45e7e3c7ad15725
for port in "${@:-arm32 arm64}"; do for port in $port; do
    nt4arch $port; O=$H/out/$port; S=$O/src/git-$V; Q=$H/../curl/out; mkdir -p $O/obj $O/Git; [ -z "${CLEAN:-}" ] || rm -rf $O/src
    [ -f $Q/$port/lib/curl.lib ] || { echo "git: ../curl/build.sh $port first"; exit 1; }
    if [ ! -f $S/.ready ]; then
        mkdir -p $O/src; tar xf out/dl/git-$V.tar.xz -C $O/src; for p in patches/*.diff; do [ ! -f "$p" ] || patch -d $S -p1 -s < "$p"; done; touch $S/.ready
    fi
    cc_all $O/obj "-O2 -w -I../common/xp" ../common/xp/{xpcompat,c99}.c; cc_all $O/obj2 "-O2 -w -I../common/xp -I../busybox/src -include ../busybox/src/xpfix.h -fno-builtin" ../busybox/src/mingwex.c; armrt $O; rm -f $O/xp.lib; "$AR4" cr $O/xp.lib $O/obj/*.obj $O/obj2/*.obj
    cc_all $O/obj/start "-O2 -w" src/gitstart.c; cc_all $O/obj/xp "-O2 -w -I../common/xp -I../busybox/src -Isrc" src/gitxp.c
    X="-include $H/src/gitxp.h -D__MINGW32__=1 -I$H/src -I$H/../busybox/src -I$H/../common/xp -I$Q/src/zlib-1.3.1 -I$Q/src/curl-8.24.0/include -DCURL_STATICLIB -DMAX_IO_SIZE=8388608 -w -Werror=implicit-function-declaration"
    PROG="git.exe git-remote-http.exe git-http-fetch.exe git-imap-send.exe git-sh-i18n--envsubst.exe git-daemon.exe git-http-backend.exe git-shell.exe"
    TEXT="git-filter-branch git-merge-octopus git-merge-one-file git-merge-resolve git-mergetool git-quiltimport git-request-pull git-submodule git-web--browse git-mergetool--lib git-sh-i18n git-sh-setup git-difftool--helper"
    (cd $S; make -k -j${CJ:-8} uname_S=MINGW uname_R=3 uname_M=$port CC="$CC4" AR="$AR4" HOST_CPU=$port CFLAGS="-O2 $X" RC=true GITLIBS="common-main.o libgit.a" BASIC_LDFLAGS="-Xlinker -wrap:main -Xlinker -wrap:__getmainargs -Xlinker -nodefaultlib:uuid.lib" ZLIB_PATH= EXTLIBS="$O/obj/start/src_gitstart.obj $O/obj/xp/src_gitxp.obj $Q/$port/lib/z.lib $O/xp.lib $ARMRT -lws2_32 -ladvapi32 -luser32 -lshell32" \
        NO_RUST=1 NO_UNIX_SOCKETS=1 NO_INET_NTOP=1 NO_INET_PTON=1 NO_OPENSSL=1 NO_ICONV=1 NEEDS_LIBICONV= NO_GETTEXT=1 NO_PERL=1 NO_PYTHON=1 NO_TCLTK=1 USE_LIBPCRE= NO_EXPAT=1 HAVE_LIBCHARSET_H= FSMONITOR_DAEMON_BACKEND= FSMONITOR_OS_SETTINGS= \
        CURL_CONFIG=false CURL_CFLAGS= CURL_LDFLAGS="$Q/$port/lib/curl.lib $Q/$port/lib/mbed.lib $Q/$port/lib/ngh2.lib" SHELL_PATH=/bin/sh PROGRAMS="$PROG" ${TARGET:-$PROG $TEXT} > $O/make.log 2>&1 || true)
    grep -aE "error:|undefined symbol|No rule|\*\*\*.*(rror [^1]|missing)" $O/make.log | sed "s#$S/##g" | cut -c1-200 | sort | uniq -c | sort -rn | head -${ERRS:-40} || true; ! grep -qaE "error:|undefined symbol" $O/make.log || exit 1
    for x in $PROG; do
        [ -f $S/$x ] || { echo "git: no $x ($port)"; exit 1; }
        python3 "$NT4/tools/peinfo.py" $S/$x --defs "$NT4/imports/$NT4_ARCH" --system "Windows XP SP1" --max-version 5.1 > $O/pe.log 2>&1 || { echo "$x:"; grep ERROR $O/pe.log; exit 1; }
    done
    ./putty.sh $port; . src/assemble.sh
done; done
