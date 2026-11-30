#!/usr/bin/env bash
# build.sh [COMPONENT...]: build the ports of this repository with the tool chain of PiXPSP1 (Microsoft C for
# ARM, the headers and libraries of its Windows XP tree): the repository is copied into the build tree of
# PiXPSP1 as ported/pixpports, and each component (a directory with a "sources" file, as in the XP tree) is
# built by its build/make-xplib.sh. With no argument: every component of components.lst, in its order.
#   PIXP_BUILD: the build tree of PiXPSP1 (default ~/pixp-build/work/RASPI). Images land in its obj/xp/image.
set -uo pipefail
R="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
W=${PIXP_BUILD:-$HOME/pixp-build/work/RASPI}
[ -f "$W/build/make-xplib.sh" ] || { echo "build.sh: no PiXPSP1 build tree at $W"; exit 1; }
mkdir -p "$W/ported/pixpports" "$R/log"
(cd "$R" && git ls-files -co --exclude-standard | grep -v "^log/" | rsync -a --files-from=- . "$W/ported/pixpports/")
[ $# -gt 0 ] || set -- $(grep -v "^#" "$R/components.lst")
st=0
for c in "$@"; do
    o="$R/log/$(echo "$c" | tr / _).out"
    (cd "$W/build" && ALLOW_UNRESOLVED=1 CJ="${CJ:-5}" NOCACHE="${NOCACHE:-0}" bash make-xplib.sh "pixpports/$c") > "$o" 2>&1
    if ! grep -q "LIB FAIL\|LINK FAILED\|CC FAIL" "$o" && grep -q "^   wrote obj/xp/\(image\|lib\)/" "$o"; then
        echo "OK   $c  $(grep -m1 "^   unresolved:" "$o" | cut -c1-120)"
    else
        echo "FAIL $c  $(grep -c "CC FAIL" "$o") sources failed; $(grep -m1 -E "CC FAIL|LINK FAILED|LNK[0-9]+|not built yet" "$o" | cut -c1-200)"; st=1
    fi
done
exit $st
