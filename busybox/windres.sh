#!/bin/sh
# windres.sh: windres for BusyBox's makefiles, by LLVM's
for w in llvm-windres llvm-windres-18 /usr/lib/llvm-18/bin/llvm-windres; do command -v $w > /dev/null && exec $w -F $([ "${NT4_ARCH:-}" = xp-arm ] && echo armv7 || echo aarch64)-w64-mingw32 "$@"; done
echo "no llvm-windres" >&2; exit 1
