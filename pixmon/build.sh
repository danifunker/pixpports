#!/usr/bin/env bash
# build.sh [arm32|arm64]: PixMon, the monitor of registry, files and processes, as out/<port>/pixmon/ (source: src/)
# The driver is built against the DDK of the port's kit, the window against its kit of Windows XP (PiXPSP1, tools/apps64)
set -euo pipefail
cd "$(dirname "$0")"; A64=${PIXPSP1:-$HOME/repos/PiXPSP1}/tools/apps64/a64.sh
for port in ${1:-arm32 arm64}; do
    O=out/$port; mkdir -p $O/sys $O/exe $O/pixmon; [ $port = arm32 ] && c=arm || c=arm64
    [ src/pixmon.ico -nt src/icon.py ] || python3 src/icon.py src/pixmon.ico
    cp src/{driver.c,driver.rc,pixmon.h,build-sys.sh} $O/sys/; cp src/{window.c,window.h,window.rc,pixmon.h,pixmon.ico,pixmon.manifest,build-exe.sh} $O/exe/
    (cd $O/sys; A64_CPU=$c "$A64" bash build-sys.sh) > $O/sys.log 2>&1 || { tail -20 $O/sys.log; exit 1; }
    (cd $O/exe; A64_CPU=$c "$A64" bash build-exe.sh) > $O/exe.log 2>&1 || { tail -20 $O/exe.log; exit 1; }
    cp $O/sys/pixmon.sys $O/exe/pixmon.exe LICENSE.txt $O/pixmon/; [ ! -f README.PIXP.md ] || cp README.PIXP.md $O/pixmon/
    echo "OK   PixMon ($port): $(stat -c %s $O/pixmon/pixmon.exe $O/pixmon/pixmon.sys | paste -sd+ | bc) bytes"
done
