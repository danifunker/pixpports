#!/usr/bin/env bash
# ssl.sh arm32|arm64 (by build.sh): OpenSSL's two static libraries, by its own makefile, to out/<port>/lib/{crypto,ssl}.lib
set -euo pipefail; cd "$(dirname "${BASH_SOURCE[0]}")"; H=$PWD; . ../common/nt4cc.sh; nt4arch $1; D=$H/out/$1/ssl; t=mingw64; [ $1 = arm64 ] || t=mingw
if [ ! -f $D/.ready ]; then
    rm -rf $D; mkdir -p $D; tar xf out/dl/$SSL.tar.gz -C $D --strip-components=1; for p in patches/ssl-*.patch; do [ ! -f $p ] || patch -d $D -p1 -s < $p; done
    (cd $D; ./Configure $t no-asm no-shared no-module no-tests no-docs no-quic no-engine no-async no-dso no-ui-console no-capieng no-apps no-autoload-config --openssldir=/Python39/ssl --prefix=/Python39/ssl > configure.log 2>&1 && make -j4 build_generated >> configure.log 2>&1); touch $D/.ready
fi
# (the library keeps the compiler's command line: not with the directories of this PC)
grep -q 'by pixpports' $D/util/mkbuildinf.pl || { sed -i 's/^my \$cflags = .*/my $cflags = "clang, by pixpports";/' $D/util/mkbuildinf.pl; rm -f $D/crypto/buildinf.h $D/crypto/libcrypto-lib-cversion.o; }
mkdir -p $H/out/$1/lib; make -C $D -k -j${CJ:-6} build_libs CC="$CC4" AR="$AR4" RANLIB=true RC=false ARFLAGS=qc CNF_CFLAGS= \
    CFLAGS="-O2 -w -Werror=implicit-function-declaration -include $H/src/pyxp.h -I$H/src -I$H/../common/xp -I$H/../common/xp/wrap" DEPFLAGS= > $D/make.log 2>&1 || { grep -E "error:|Error " $D/make.log | head -${ERRS:-20}; exit 1; }
cp $D/libcrypto.a $H/out/$1/lib/crypto.lib; cp $D/libssl.a $H/out/$1/lib/ssl.lib
