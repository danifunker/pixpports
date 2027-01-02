# sources.py: the lists of files to compile, out of the project files of wxWidgets and FileZilla, and out of the makefile of its fzsftp
import os, re
S = 'out/src/'
W, F = 'wxWidgets-3.0.5/', 'filezilla/src/'


def project(p, drop=()):
    t = open(S + p, encoding='utf-8-sig').read()
    d = os.path.dirname(p)
    names = [os.path.normpath(os.path.join(d, x.replace('\\', '/'))) for x in re.findall(r'ClCompile Include="([^"]+)"', t)]
    return [f for f in names if not f.endswith(tuple(drop)) and os.path.isfile(S + f)]


def makefile(p, name):
    t = open(S + p).read().replace('\\\n', ' ')
    return [os.path.join(os.path.dirname(p), f) for f in re.search(r'^%s\s*=(.*)$' % name, t, re.M).group(1).split() if f.endswith('.c')]


def write(name, files):
    seen = sorted(set(files), key=files.index)
    with open('out/%s.txt' % name, 'w') as f:
        f.write('\n'.join(seen) + '\n')


wx = []
for lib in ('base', 'core', 'adv', 'aui', 'xml', 'net', 'xrc', 'html'):
    wx += project(W + 'build/msw/wx_vc10_%s.vcxproj' % lib, ('dummy.cpp', 'generic/accel.cpp', 'generic/fdrepdlg.cpp', 'generic/listctrl.cpp'))
write('wx', wx)
for lib in ('png', 'zlib', 'expat', 'regex'):
    write('wx' + lib, project(W + 'build/msw/wx_vc10_wx%s.vcxproj' % lib))
write('engine', project(F + 'engine/engine.vcxproj'))
write('interface', project(F + 'interface/interface.vcxproj'))
write('tinyxml', project(F + 'tinyxml/tinyxml.vcxproj'))
P, Q = F + 'putty/Makefile.am', F + 'putty/windows/Makefile.am'
write('putty', makefile(P, 'libfzputtycommon_a_SOURCES') + makefile(Q, 'libfzputtycommon_win_a_SOURCES'))
write('fzsftp', [F + 'putty/pproxy.c'] + makefile(P, 'fzsftp_SOURCES') + makefile(Q, 'libfzsftp_win_a_SOURCES'))
write('fzputtygen', makefile(P, 'fzputtygen_SOURCES'))
write('idn', ['libidn-1.42/lib/%s.c' % f for f in ('idna', 'nfkc', 'punycode', 'stringprep', 'rfc3454', 'profiles', 'toutf8', 'idn-free')])
