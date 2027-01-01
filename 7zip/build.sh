#!/usr/bin/env bash
# build.sh [arm32] [arm64]: 7-Zip 26.07 for the ports of PiXPSP1, with its SDK (obj/xp/sdk of a build tree, made by
# build/make-xpsdk.sh there). The source is that of 7-zip.org, fetched once and checked, with patches/*.diff over it;
# 7-Zip's own makefiles build it. Output: out/<port>/7-Zip/ (the program's directory) and out/7z2607-pixpsp1-<port>.exe,
# 7-Zip's own installer with that directory in it.
#   PIXP_BUILD_ARM32, PIXP_BUILD_ARM64   the build trees (default ~/pixp-build/work/RASPI, .../work64/RASPI)
#   CLEAN=1                              from the beginning
set -euo pipefail
H="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; cd "$H"
V=2607 U=https://github.com/ip7z/7zip/releases/download/26.07
[ $# -gt 0 ] || set -- arm32 arm64
mkdir -p out/dl
get() { [ -f "out/dl/$1" ] || curl -fsSL -o "out/dl/$1" "$U/$1"; echo "$2  out/dl/$1" | sha256sum -c --quiet - || { rm -f "out/dl/$1"; exit 1; }; }
get 7z$V-src.tar.xz f1ed25ecc098873afa6de38ebc19c796920f43b28521cd93019a4141da9bebe7
# (the help, the translations and the texts are not in the source: those of the release for ARM64, a 7z archive)
get 7z$V-arm64.exe bec93af5b000d67803afe3190fff6d4194132fadd77aaf1719eeedbd86b54178
Z=$(command -v 7z || command -v 7zz || command -v 7za) || { echo "7zip: 7z of this machine is needed to pack the installer"; exit 1; }
for port in "$@"; do
    case $port in
    arm32) A=arm; B=${PIXP_BUILD_ARM32:-$HOME/pixp-build/work/RASPI} ;;
    arm64) A=arm64; B=${PIXP_BUILD_ARM64:-$HOME/pixp-build/work64/RASPI} ;;
    *) echo "usage: build.sh [arm32] [arm64]"; exit 2 ;;
    esac
    SDK=$B/obj/xp/sdk; MSVC=${MSVC_DIR:-$(readlink -f "$B/../../nt35")/msvc}; O=out/$port; S=$O/src
    [ -f "$SDK/lib/$A/xpcrt.lib" ] || { echo "7zip: no SDK for $port in $SDK (build/make-xpsdk.sh of PiXPSP1)"; exit 1; }
    [ -z "${CLEAN:-}" ] || rm -rf "$S"
    if [ ! -f "$S/.ready" ]; then
        rm -rf "$S"; mkdir -p "$S"; tar -xJf out/dl/7z$V-src.tar.xz -C "$S"
        for p in patches/*.diff; do [ ! -f "$p" ] || patch -d "$S" -p1 --binary -s < "$p"; done
        [ $A != arm64 ] || docker run --rm --network none -u "$(id -u):$(id -g)" -v "$H/$S":/s -w /s/Asm/arm64 --entrypoint clang "${CLANG_IMAGE:-pixp-clang}" \
            --target=aarch64-pc-windows-msvc -c -o /s/LzmaDecOpt.obj LzmaDecOpt.S
        touch "$S/.ready"
    fi
    docker run --rm --network none -e A=$A -v "$MSVC":/opt/msvc:ro -v "$SDK":/sdk:ro -v "$H":/src -w "/src/$S" \
        -e OWN="$(id -u):$(id -g)" --entrypoint bash tenox7/msvc-arm32 /src/build-in.sh
    D=$O/7-Zip; rm -rf "$D"; mkdir -p "$D"
    "$Z" x -y -o"$D" out/dl/7z$V-arm64.exe Lang 7-zip.chm descript.ion History.txt License.txt readme.txt > /dev/null
    for f in UI/Console/$A/7z.exe UI/GUI/$A/7zG.exe UI/FileManager/$A/7zFM.exe UI/Explorer/$A/7-zip.dll Bundles/Format7zF/$A/7z.dll \
        Bundles/SFXWin/$A/7z.sfx Bundles/SFXCon/$A/7zCon.sfx; do cp "$S/CPP/7zip/$f" "$D/"; done
    cp "$S/C/Util/7zipUninstall/$A/7zipUninstall.exe" "$D/Uninstall.exe"
    # (the installer unpacks LZMA alone, without the filters for machine code)
    rm -f "$O/files.7z"; ( cd "$D" && "$Z" a -t7z -mx=9 -m0=lzma:d=64m -mf=off -ms=on ../files.7z . > /dev/null )
    cat "$S/C/Util/7zipInstall/$A/7zipInstall.exe" "$O/files.7z" > out/7z$V-pixpsp1-$port.exe; rm "$O/files.7z"
    echo "OK   $port  $(stat -c %s out/7z$V-pixpsp1-$port.exe) bytes, $H/out/7z$V-pixpsp1-$port.exe"
done
