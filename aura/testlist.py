#!/usr/bin/env python3
"""testlist.py T O HOME: what tests.sh compiles, links and runs, from the host build in T/b"""
import json, os, re, subprocess, sys
T, O, H, DR = sys.argv[1:5]; B = os.path.abspath(T + '/b'); A = os.path.abspath(T + '/au'); os.makedirs(O + '/au/bin', exist_ok=True)
cc = {os.path.normpath(B + '/' + c['output']): c for c in json.load(open(B + '/compile_commands.json'))}
tests = json.loads(subprocess.run(['ctest', '--show-only=json-v1'], cwd=B, capture_output=True, text=True).stdout)['tests']
links = {}; libs = {}
for d, _, f in os.walk(B):
    if 'link.txt' in f:
        for line in open(d + '/link.txt'):
            w = line.replace('"', '').split(); top = os.path.dirname(os.path.dirname(d))
            obj = [os.path.normpath(top + '/' + x) for x in w if x.endswith('.o')]; ar = [os.path.normpath(top + '/' + x) for x in w if x.endswith('.a')]
            if w[0].endswith('/ar'): libs[os.path.normpath(top + '/' + w[2])] = obj
            elif '-o' in w: links[os.path.normpath(top + '/' + w[w.index('-o') + 1])] = (obj, ar)
SKIP = ('aura_engine', 'aura_quickjs', 'aura_mbedtls', 'aura_posix')
objs = {}; ld = []; run = []; n = 0
def obj(o):
    if o not in objs:
        c = cc[o]; fl = ' '.join(x for x in c['command'].split() if re.match(r'-[DI]', x) and not re.match(r'-D(AURA_MBEDTLS|AU_UA|MBEDTLS|TF_PSA|NDEBUG)', x))
        objs[o] = (os.path.abspath(O) + '/o/' + re.sub(r'\W+', '_', os.path.relpath(o, B)) + '.obj', c['file'], fl.replace('\\"', '"').replace(A, DR + '/au').replace('-I' + DR + '/au', '-I' + A))
    return objs[o][0]
done = set()
for t in tests:
    c = t['command']; e = c[0]
    if e not in links: continue
    name = os.path.basename(e)
    if e not in done:
        done.add(e); o, a = links[e]; l = [obj(x) for x in o]
        for x in a:
            if not any(s in x for s in SKIP): l += [obj(y) for y in libs[x]]
        ld.append(' '.join([os.path.abspath(O) + '/au/bin/' + name + '.exe'] + l))
    n += 1; run.append((t['name'], ' '.join(['bin/' + name] + [('"%s"' if ' ' in x or not x else '%s') % x.replace(B, DR + '/au/b').replace(A, DR + '/au') for x in c[1:]])))
open(O + '/cc.txt', 'w').write(''.join('|'.join(v) + '\n' for v in objs.values())); open(O + '/ld.txt', 'w').write('\n'.join(ld) + '\n')
open(O + '/au/run.txt', 'w', newline='\n').write(''.join('%s|%s\n' % r for r in run)); print(n, 'tests,', len(ld), 'programs')
