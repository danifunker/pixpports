#!/usr/bin/env bash
# libs.sh arm32|arm64 (by build.sh): the libraries for encryption of FileZilla, by their own makefiles: gmp, nettle and GnuTLS,
# with the compiler of ../common/nt4cc.sh, to out/<port>/lib/*.lib and out/<port>/inc
set -euo pipefail
H="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; cd "$H"; . ../common/nt4cc.sh; port=$1; nt4arch $port; O=$H/out/$port; P=$O/pre
mkdir -p $O/lib $P/lib/pkgconfig; export PATH=$NT4/tools/x86/bin:$PATH
case $port in arm32) HOST=arm-w64-mingw32 ;; arm64) HOST=aarch64-w64-mingw32 ;; esac
cc_all $O/obj/compat "-O2 -I$H/../common/xp -w" ../common/xp/{xpcompat,c99}.c; archive $O/lib/xpcompat.lib $O/obj/compat; cp $O/lib/xpcompat.lib $O/lib/bcrypt.lib; cp $NT4/target/crt/$NT4_ARCH/nt4c99.lib $O/lib/
B="-O2 -w -fmacro-prefix-map=$H/out/src/= -include $H/src/fzlibs.h -I$H/../common/xp/wrap -I$H/../common/xp"
conf() { # DIRECTORY ARGUMENTS...: out-of-tree configure, make, make install (into out/<port>/pre)
    local n=$1 d=$O/b/$1; shift; mkdir -p $d; [ ! -f $d/.done ] || return 0
    (cd $d; [ -f config.status ] || $H/out/src/$n/configure --host=$HOST --build=x86_64-pc-linux-gnu --prefix=$P --libdir=$P/lib --enable-static --disable-shared \
        CC="$CC4" AR="$AR4" RANLIB="$NT4/tools/x86/nt4-ranlib" NM="llvm-nm-18" RC=false WINDRES=false CFLAGS="$B ${XF:-}" CPPFLAGS="-I$P/include" LDFLAGS="-L$P/lib -L$O/lib" \
        PKG_CONFIG_LIBDIR=$P/lib/pkgconfig "$@" > conf.log 2>&1 || { echo "== $n ($port) configure"; tail -5 conf.log; exit 1; }
     [ -z "${POST:-}" ] || eval "$POST"
     (for s in ${SUB:-.}; do make -k -C $s -j${CJ:-4} ${MK:-} || exit 1; done) > make.log 2>&1 || { echo "== $n ($port) make"; grep -E "error:|undefined|\*\*\*" make.log | head -${ERRS:-12}; exit 1; }
     (for s in ${SUB:-.}; do make -k -C $s install ${MK:-} || exit 1; done) > inst.log 2>&1 || { echo "== $n ($port) install"; grep -E "error:|\*\*\*" inst.log | head; exit 1; }); touch $d/.done; echo "OK   $n ($port)"
}
CC_FOR_BUILD=gcc conf gmp-6.3.0 --disable-assembly --disable-cxx
MK="SUBDIRS=" conf nettle-3.10.1 --disable-assembler --disable-documentation --disable-openssl --enable-public-key
[ "${2:-}" != first ] || exit 0
XF="-DASN1_STATIC" SUB="gl lib" MK="GL_CFLAG_GNULIB_WARNINGS= WARN_CFLAGS=" conf gnutls-3.8.9 gt_cv_ssize_t=yes ac_cv_type_ssize_t=yes --disable-doc --disable-tools --disable-tests --disable-cxx --disable-nls --with-included-libtasn1 --with-included-unistring --without-p11-kit --without-tpm --without-tpm2 --without-idn \
    --without-zlib --without-brotli --without-zstd --disable-hardware-acceleration --disable-padlock --disable-libdane --disable-guile --disable-full-test-suite --enable-threads=windows --with-default-trust-store-file= --without-system-priority-file
for l in $P/lib/lib*.{a,lib}; do n=$(basename $l); n=${n%.*}; cp $l $O/lib/${n#lib}.lib; done; llvm-ar-18 d $O/lib/gnutls.lib libgnu_la-strnlen.o    # (the C library of the ports has it)
ls $O/lib | tr "\n" " "; echo
