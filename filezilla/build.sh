#!/usr/bin/env bash
# build.sh [arm32] [arm64]: FileZilla 3.9.0.5, the last of FileZilla for Windows XP, for the ports of PiXPSP1, with the SSH part (PuTTY's) of
# FileZilla 3.39.0 and GnuTLS 3.8.9, so that it still speaks with the servers of today. wxWidgets and FileZilla with Microsoft C in
# a container (../common/ms.sh), the libraries for encryption by libs.sh. The sources are fetched once and their checksums checked.
# Needs ../sqlite built (its source). Output: out/<port>/FileZilla/       (from the beginning: delete out/src and out/<port> first)
set -euo pipefail
H="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; cd "$H"; . ../common/ms.sh
[ $# -gt 0 ] || set -- arm32 arm64
DEB=https://archive.debian.org/debian/pool/main/f/filezilla
mkdir -p out/dl out/src
get() { # URL SHA256 [NAME]
    local f=out/dl/${3:-$(basename "$1")}
    [ -f "$f" ] || { curl -fsSL -o "$f.part" "$1"; mv "$f.part" "$f"; }
    echo "$2  $f" | sha256sum -c --quiet || { echo "filezilla: $f is not what was expected"; exit 1; }
}
get $DEB/filezilla_3.9.0.5.orig.tar.bz2 d8497b9f91929fabe44b0cf573745fd22091663519f85ea5a7bb07df1aa0ea05
get $DEB/filezilla_3.39.0.orig.tar.bz2 fb515e93775e5ad94ff2755b39605b62b3e8fcfc1125757f411d8f580d16444f
get https://github.com/wxWidgets/wxWidgets/releases/download/v3.0.5/wxWidgets-3.0.5.tar.bz2 8aacd56b462f42fb6e33b4d8f5d40be5abc3d3b41348ea968aa515cc8285d813
get https://ftp.gnu.org/gnu/gmp/gmp-6.3.0.tar.xz a3c2b80201b89e68616f4ad30bc66aee4927c3ce50e33929ca819d5c43538898
get https://ftp.gnu.org/gnu/nettle/nettle-3.10.1.tar.gz b0fcdd7fc0cdea6e80dcf1dd85ba794af0d5b4a57e26397eee3bc193272d9132
get https://www.gnupg.org/ftp/gcrypt/gnutls/v3.8/gnutls-3.8.9.tar.xz 69e113d802d1670c4d5ac1b99040b1f2d5c7c05daec5003813c049b5184820ed
get https://ftp.gnu.org/gnu/libidn/libidn-1.42.tar.gz d6c199dcd806e4fe279360cb4b08349a0d39560ed548ffd1ccadda8cdecb4723
Q=../sqlite/out/src/sqlite-amalgamation-3550000/sqlite3.c; [ -f $Q ] || { echo "filezilla: no $Q: build ../sqlite first"; exit 1; }
if [ ! -f out/src/.ready ]; then
    for f in out/dl/{gmp,gnutls,libidn,nettle,wxWidgets}*.tar.*; do tar xf $f -C out/src; done
    mkdir -p out/src/new; tar xf out/dl/filezilla_3.9.0.5.orig.tar.bz2 -C out/src; tar xf out/dl/filezilla_3.39.0.orig.tar.bz2 -C out/src/new
    mv out/src/filezilla-3.9.0.5 out/src/filezilla; mv out/src/filezilla/src/putty out/src/putty-old; cp -r out/src/new/filezilla-3.39.0/src/putty out/src/filezilla/src/putty
    for p in patches/*.diff; do patch -d out/src -p1 -s < "$p"; done; touch out/src/.ready
fi
python3 -I src/sources.py
for port in "$@"; do
    D=out/$port/FileZilla; R=out/src/filezilla/src/interface/resources; mkdir -p out/$port/obj $D/resources $D/docs
    ./libs.sh $port; python3 -I src/setup.py $port
    MSD=filezilla ms $port make -k --no-print-directory -j${CJ:-6} -f src/Makefile
    cp $R/{*.png,defaultfilters.xml,finished.wav,theme.xml} $D/resources/
    for d in xrc 16x16 20x20 24x24 32x32 48x48 blukis cyril lone minimal opencrystal sun tango; do cp -r $R/$d $D/resources/; done; find $D/resources -name 'Makefile*' -delete
    for f in out/src/filezilla/locales/*.po; do l=$(basename $f .po); mkdir -p $D/locales/$l; msgfmt -o $D/locales/$l/filezilla.mo $f 2> /dev/null || rmdir $D/locales/$l; done
    cp out/src/filezilla/{GPL.html,NEWS,AUTHORS} README.PIXP.md $D/; cp out/src/filezilla/docs/fzdefaults.xml.example $D/docs/
    find $D -maxdepth 1 \( -name '*.log' -o -name '*.exp' -o -name '*.lib' -o -name '*.manifest' \) -delete
    echo "OK   FileZilla ($port): $(du -sk $D | cut -f1) KB"
done
