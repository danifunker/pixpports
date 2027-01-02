#!/usr/bin/env python3
"""crate-licenses.py LEGCON TARGET: the licences of the crates legcon's two programs link, each text once"""
import glob, os, subprocess, sys
src, target = sys.argv[1:]
crates = {}
for d in ('frontends/win32', '.'):
    out = subprocess.run(['cargo', 'tree', '-e', 'normal', '--target', target, '--prefix', 'none', '-f', '{p}|{l}|{r}'], cwd=os.path.join(src, d),
                         env=dict(os.environ, RUSTUP_TOOLCHAIN='1.90.0'), capture_output=True, text=True, check=True).stdout
    for l in out.splitlines():
        if '|' in l and not l.startswith(('legcon', 'lc-')):
            p, lic, repo = l.split('|', 2); n, v = p.split()[:2]; crates[n, v[1:]] = (lic, repo.replace(' (*)', ''))
root = os.environ.get('CARGO_HOME', os.path.expanduser('~/.cargo')) + '/registry/src'
texts, no = {}, []
print('Rust packages in this program (name, version, licence, source):\r\n\r')
for (n, v), (lic, repo) in sorted(crates.items()):
    print(f'{n} {v}: {lic or "see below"}  {repo}\r')
    fs = [f for f in glob.glob(f'{root}/*/{n}-{v}/*') if os.path.basename(f).upper().startswith(('LICENSE', 'LICENCE', 'COPYING', 'UNLICENSE', 'NOTICE')) and os.path.isfile(f)]
    if not fs: no.append(n)
    for f in fs:
        t = open(f, errors='replace').read().replace('\r\n', '\n').strip()
        texts.setdefault(t, []).append(f'{n} {v}')
print('the Rust standard library: MIT OR Apache-2.0  https://github.com/rust-lang/rust\r')
if no: print('\r\nWithout a licence file of their own (the licence named above holds): ' + ', '.join(no) + '\r')
for t, who in texts.items():
    print('\r\n' + '=' * 100 + '\r\n' + ', '.join(sorted(set(who))) + '\r\n\r\n' + t.replace('\n', '\r\n') + '\r')
