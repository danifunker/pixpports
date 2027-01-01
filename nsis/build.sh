#!/usr/bin/env bash
# build.sh [arm32] [arm64]: NSIS 3.12, the installer maker, with the parts that run on PiXPSP1 (the program an installer
# is made of, and the plug-ins) for both ports. makensis itself runs on this machine. The source is NSIS's, fetched once,
# with patches/*.diff over it: the target arm-unicode, and a System plug-in that calls any function on both.
# Output: out/nsis (makensis, Stubs, Plugins, Include, Contrib). A script says "Target arm-unicode" or "Target
# arm64-unicode" first, and "SetCompressor /SOLID lzma" (or nothing, for zlib): the stubs there are. Both ports are needed, for
# makensis starts with the stub of ARM64.
# Needs g++, zlib, and SCons (fetched into out/ by pip, in a container, when this machine has none).
#   PIXP_BUILD_ARM32, PIXP_BUILD_ARM64   the build trees (default ~/pixp-build/work/RASPI, .../work64/RASPI)
set -euo pipefail
H="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; cd "$H"
COMMIT=e3f60402bcdf7be822d159b531c6e38ddf32de12     # v3.12
[ $# -gt 0 ] || set -- arm32 arm64
if [ ! -f out/src/.ready ]; then
    mkdir -p out; rm -rf out/src; git init -q out/src; git -C out/src fetch -q --depth 1 https://github.com/NSIS-Dev/nsis.git $COMMIT
    git -C out/src -c advice.detachedHead=false checkout -q FETCH_HEAD
    for p in patches/*.diff; do patch -d out/src -p1 --binary -s < "$p"; done
    touch out/src/.ready
fi
if [ ! -x out/nsis/makensis ]; then
    SC="scons"
    if ! command -v scons > /dev/null; then
        [ -d out/py ] || { mkdir -p out/py; docker run --rm -u "$(id -u):$(id -g)" -e HOME=/tmp -v "$H/out/py":/py python:3.12 pip -q install --no-cache-dir --disable-pip-version-check --target /py scons==4.11.1; }
        SC="env PYTHONPATH=$H/out/py python3 $H/out/py/bin/scons"
    fi
    ( cd out/src && $SC -j6 SKIPSTUBS=all SKIPPLUGINS=all SKIPUTILS=all SKIPMISC=all NSIS_CONFIG_CONST_DATA_PATH=no PREFIX="$H/out/nsis" \
        VERSION=3.12 STRIP=yes install-compiler install-data ) > out/host.log 2>&1 || { tail -20 out/host.log; exit 1; }
fi
for port in "$@"; do
    case $port in
    arm32) A=arm; B=${PIXP_BUILD_ARM32:-$HOME/pixp-build/work/RASPI} ;;
    arm64) A=arm64; B=${PIXP_BUILD_ARM64:-$HOME/pixp-build/work64/RASPI} ;;
    *) echo "usage: build.sh [arm32] [arm64]"; exit 2 ;;
    esac
    SDK=$B/obj/xp/sdk; MSVC=${MSVC_DIR:-$(readlink -f "$B/../../nt35")/msvc}
    [ -f "$SDK/lib/$A/xpcrt.lib" ] || { echo "nsis: no SDK for $port in $SDK (build/make-xpsdk.sh of PiXPSP1)"; exit 1; }
    docker run --rm --network none -e A=$A -v "$MSVC":/opt/msvc:ro -v "$SDK":/sdk:ro -v "$H":/src -w /src/out/src \
        -e OWN="$(id -u):$(id -g)" --entrypoint bash tenox7/msvc-arm32 /src/build-in.sh
done
