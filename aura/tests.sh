#!/usr/bin/env bash
# tests.sh arm32|arm64 DRIVE: Aura's own tests (its tests/ directory) for PiXP: out/t/<port>/au.zip, to unpack as DRIVE\au, and in it
# run.bat, which runs every test and writes DRIVE\au\res.txt. On this machine first: cmake -S out/t/au -B out/t/b (the host build of
# the same sources, whose list of tests and link lines are used here).
set -euo pipefail
H="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; cd "$H"; . ../common/nt4cc.sh
port=$1; nt4arch $port; T=out/t A=out/t/au B=out/t/b O=out/t/$port L=out/$port/lib; mkdir -p $O/bin $O/o
python3 testlist.py $T $O "$H" $2           # $O/cc.txt: object, source, flags; $O/ld.txt: program, objects; $O/au/run.bat
SRC=out/src/aura; W=$A/src/platform/win32
COMMON="-O2 -DNDEBUG -include $H/src/xpfix.h -include $H/src/testfix.h -I$H/src -I$H/../common/xp -w -ffp-contract=off -DAU_UA_KIND=4 -DAURA_MBEDTLS_SERVER -I$A/third_party/mbedtls-config -I$A/third_party/mbedtls/include -I$A/third_party/mbedtls/tf-psa-crypto/include -I$A/third_party/mbedtls/tf-psa-crypto/drivers/builtin/include -I$A/third_party/quickjs -I$A/src"
one() { local f=${3:-}; [ "$1" -nt "$2" ] || "$CC4" -c $COMMON $f -o "$1" "$2" 2> "$1.log" || { rm -f "$1"; echo "CC FAIL $2: $(grep -m2 error "$1.log" | cut -c1-200)"; }; }
ld() { local e=$1; shift; "$CC4" -o "$e" $ARMRT "$@" $O/posix.lib $PWD/$L/{engine,long,inherit,qjs,mbed,compat}.lib -lwsock32 -lshell32 -lole32 -luser32 -ladvapi32 -Xlinker -stack:8388608 -Xlinker -nodefaultlib:uuid.lib 2> "$e.log" || { echo "LINK FAIL $(basename $e): $(grep -oE 'undefined symbol: .*' "$e.log" | sort -u | head -5 | tr '\n' ' ')"; rm -f "$e"; }; }
export -f one ld; export COMMON O L ARMRT=
mkdir -p $O/posix; for f in posix_win clock_win entropy_win files_win coro_win net_win downloads_win blocking_win; do one $O/posix/$f.obj $W/$f.c "-I$W -DAU_HEAP_ZONE=1"; done; one $O/posix/fontdir.obj $A/src/platform/posix/fontdir_posix.c; one $O/posix/testlib.obj testlib.c; archive $O/posix.lib $O/posix
armrt $O; export ARMRT
xargs -P ${CJ:-12} -d '\n' -I{} bash -c 'IFS="|" read -r o s f <<< "$1"; one "$o" "$s" "$f"' _ {} < $O/cc.txt
xargs -P ${CJ:-12} -d '\n' -I{} bash -c 'ld $1' _ {} < $O/ld.txt
ls $O/au/bin/*.exe | wc -l
