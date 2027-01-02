#!/usr/bin/env python3
"""embed.py IN OUT DIRECTORY...: a C source with every #embed "FILE" written out as numbers (clang 18 does not know #embed)"""
import os, re, sys
src, out, dirs = sys.argv[1], sys.argv[2], sys.argv[3:]
def put(m):
    for d in [os.path.dirname(src)] + dirs:
        if os.path.exists(os.path.join(d, m[1])): return ','.join(map(str, open(os.path.join(d, m[1]), 'rb').read()))
    return m[0]         # (one of the branch not compiled)
open(out, 'w').write(re.sub(r'^#embed "([^"]+)"', put, open(src).read(), flags=re.M))
