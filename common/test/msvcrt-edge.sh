#!/usr/bin/env bash
# msvcrt-edge.sh: out/edge-arm32.exe and out/edge-arm64.exe of msvcrt-edge.c, to run on PiXPSP1 (see msvcrt-edge.md)
set -euo pipefail; cd "$(dirname "${BASH_SOURCE[0]}")"; . ../nt4cc.sh; O=${1:-out}; mkdir -p "$O"
for p in arm32 arm64; do nt4arch $p; "$CC4" -O1 -w -c -o "$O/$p.obj" msvcrt-edge.c; link_exe "$O/edge-$p.exe" "$O/$p.obj"; done
