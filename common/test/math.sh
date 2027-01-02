#!/usr/bin/env bash
# math.sh OUT: builds math.c for both ports (OUT/math-<port>.exe, to run on PiXP) and runs it here (OUT/math.ref).
# math.sh OUT FILE: compares what one printed: the exact functions to the bit, those marked ~ to 1e-6 (float), 1e-13
set -euo pipefail; O=$(realpath "$1"); F=${2:+$(realpath "$2")}; cd "$(dirname "$0")"; . ../nt4cc.sh
if [ -z "$F" ]; then
    gcc -O1 -fno-builtin -o $O/math-host math.c -lm; $O/math-host > $O/math.ref
    for p in arm32 arm64; do nt4arch $p; cc_all $O/ma-$p "-O1 -fno-builtin -w -I../xp" math.c ../xp/c99.c; armrt $O/ma-$p; link_exe $O/math-$p.exe $O/ma-$p/{math,xp_c99}.obj $ARMRT; done; exit
fi
python3 - $O/math.ref "$F" <<'PY'
import sys,struct
val=lambda l: struct.unpack(">d", bytes.fromhex(l[2]))[0]
a=[l.split() for l in open(sys.argv[1])]; b=[l.split() for l in open(sys.argv[2],errors='replace') if len(l.split())==4]; bad=0
if len(a)!=len(b): print('lines', len(a), len(b)); bad=1
for x,y in zip(a,b):
    if x[0]!=y[0]: print('order',x,y); bad+=1; break
    u,v=val(x),val(y); tol=1e-6 if x[0].endswith('f') else 1e-13
    if (x[0][0]=='~' and u!=v and not abs(u-v)<=tol*max(abs(u),1e-30)) or (x[0][0]!='~' and x[2]!=y[2]): bad+=1; print(x,y) if bad<12 else 0
print('FAIL' if bad else 'PASS', len(a), 'values')
PY
