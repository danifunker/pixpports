#!/usr/bin/env bash
# setjmp.sh OUT: builds setjmp.c for both ports (OUT/setjmp-<port>.exe, to run on PiXP)
set -euo pipefail; O=$(realpath "$1"); cd "$(dirname "$0")"; . ../nt4cc.sh
for p in arm32 arm64; do nt4arch $p; cc_all $O/sj-$p "-O2 -w -I../xp" setjmp.c; link_exe $O/setjmp-$p.exe $O/sj-$p/setjmp.obj; done
