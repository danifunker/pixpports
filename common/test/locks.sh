#!/usr/bin/env bash
# locks.sh OUT: builds locks.c for both ports, OUT/locks-<port>.exe, to run on PiXP
set -euo pipefail; O=$(realpath "$1"); cd "$(dirname "$0")"; . ../nt4cc.sh
for p in arm32 arm64; do nt4arch $p; mkdir -p $O/lk-$p; cc_all $O/lk-$p "-O2 -w -I../xp" locks.c ../xp/xpcompat.c; armrt $O/lk-$p; link_exe $O/locks-$p.exe $O/lk-$p/{locks,xp_xpcompat}.obj $ARMRT -lws2_32 -ladvapi32; done
