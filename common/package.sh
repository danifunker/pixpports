#!/usr/bin/env bash
# package.sh [APP...]: every download of a release, from what the build scripts made, each with its licences (licenses.sh), or those of the apps named:
#   release/<app>-<version>-pixpsp1-<port>.zip        one directory: the program, README-PIXP.txt, licenses/
#   release/<app>-<version>-pixpsp1-<port>-setup.exe  the installer, where there is one (../nsis/make-installers.sh)
#   release/<app>-<version>-pixpsp1-src.zip           the sources as fetched, with the patches and scripts of the port
#   release/SHA256SUMS.txt
# Then ../wiki/make.py writes the pages of the wiki, with the sizes.
set -euo pipefail
R="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"; cd "$R"; O=$R/release; T=$(mktemp -d); mkdir -p "$O"
APPS=" $* "; want() { [ "$APPS" = "  " ] || [[ $APPS == *" $1 "* ]]; }
pack() { ( cd "$T"; zip -q -r -X -9 "$T/$1.zip" "$1" ); mv "$T/$1.zip" "$O/$1.zip"; echo "$(stat -c %s "$O/$1.zip") $1.zip"; }
# app version directory-of-the-build
while read -r app ver dir; do want $app || continue
    for port in arm32 arm64; do
        n=$app-$ver-pixpsp1-$port; cp -r "$R/${dir//@/$port}" "$T/$n"; rm -rf "$T/$n/licenses" "$T/$n/Uninstall.exe"
        [ ! -f "$T/$n/README.PIXP.md" ] || rm "$T/$n/README.PIXP.md"
        case $app in 7zip) d=7zip ;; npp) d=notepadpp ;; *) d=$app ;; esac
        sed 's/$/\r/' "$d/README.PIXP.md" > "$T/$n/README-PIXP.txt"; common/licenses.sh $d $port "$T/$n"; pack "$n"
    done
done <<'LIST'
curl 8.24.0 curl/out/@/curl
ffmpeg 8.1.4 ffmpeg/out/@/ffmpeg
busybox FRP-6354 busybox/out/@/busybox
mupdf 1.28.7 mupdf/out/@/MuPDF
legcon 0.1.0 legcon/out/@/legcon
7zip 26.07 7zip/out/@/7-Zip
npp 7.9.2 notepadpp/out/@/Notepad++
aura 0.10.0 aura/out/@/Aura
python 3.9.25 python/out/@/Python39
vlc 3.0.22 vlc/out/@/VLC
LIST
# the sources: what was fetched, and the directories of the port as they are in git (or would be)
src() { # APP VERSION DIRECTORIES -- FILES
    want $1 || return 0; local n=$1-$2-pixpsp1-src dirs=() d; shift 2; mkdir -p "$T/$n/upstream"
    while [ "$1" != -- ]; do dirs+=("$1"); shift; done; shift
    git ls-files -co --exclude-standard -z -- "${dirs[@]}" common | xargs -0 cp --parents -t "$T/$n"
    for d in "$@"; do cp -r "$d" "$T/$n/upstream/"; done; pack "$n"; }
CD=curl/out/dl
src curl 8.24.0 curl -- $CD/curl-*.tar.xz $CD/mbedtls-*.tar.bz2 $CD/nghttp2-*.tar.xz $CD/zlib-*.tar.xz $CD/cacert.pem
src ffmpeg 8.1.4 ffmpeg curl -- ffmpeg/out/dl/ffmpeg-*.tar.xz $CD/mbedtls-*.tar.bz2 $CD/zlib-*.tar.xz
src busybox FRP-6354 busybox -- busybox/out/dl/*.tar.gz
src mupdf 1.28.7 mupdf nsis/scripts -- mupdf/out/dl/*.tar.gz
git -C legcon/out/src archive --format=tar.gz --prefix=legcon/ -o "$T/legcon-477c502.tar.gz" 477c502
src legcon 0.1.0 legcon nsis/scripts -- "$T/legcon-477c502.tar.gz"
src 7zip 26.07 7zip -- 7zip/out/dl/7z2607-src.tar.xz
git -C notepadpp/out/dl/npp archive --format=tar.gz --prefix=npp/ -o "$T/notepad-plus-plus-7.9.2.tar.gz" HEAD
src npp 7.9.2 notepadpp nsis/scripts -- "$T/notepad-plus-plus-7.9.2.tar.gz"
git -C aura/out/dl/aura archive --format=tar.gz --prefix=aura/ -o "$T/aura-25b7eb7.tar.gz" 25b7eb7
src aura 0.10.0 aura nsis/scripts -- "$T/aura-25b7eb7.tar.gz"
src python 3.9.25 python nsis/scripts -- curl/out/dl/cacert.pem python/out/dl/*.tar.* python/out/dl/sqlite.zip
src vlc 3.0.22 vlc python/src/dllmain.c ffmpeg/src curl nsis/scripts -- vlc/out/dl/*.tar.* curl/out/dl/zlib-*.tar.xz
! want 7zip || { cp 7zip/out/7z2607-pixpsp1-arm32.exe "$O/7zip-26.07-pixpsp1-arm32-setup.exe"; cp 7zip/out/7z2607-pixpsp1-arm64.exe "$O/7zip-26.07-pixpsp1-arm64-setup.exe"; }
nsis/make-installers.sh > /dev/null; for f in nsis/out/installers/*.exe; do b=$(basename $f); ! want ${b%%-*} || cp $f "$O/"; done
( cd "$O"; sha256sum *.zip *.exe > SHA256SUMS.txt; wc -l < SHA256SUMS.txt ); echo "left in $T: the directories packed"
