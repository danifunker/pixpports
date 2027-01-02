# setup.py PORT: wxWidgets' settings (include/wx/msw/setup.h) less what FileZilla has no use for, to out/PORT/wxinc/wx/setup.h
import os, re, sys
t = open('out/src/wxWidgets-3.0.5/include/wx/msw/setup.h').read()
off = '''MEDIACTRL RIBBON PROPGRID STC WEBVIEW RICHTEXT GLCANVAS GRAPHICS_CONTEXT LIBTIFF LIBJPEG STACKWALKER DEBUGREPORT CRASHREPORT ON_FATAL_EXCEPTION
COMPILER_TLS JOYSTICK DIALUP_MANAGER URL FS_INET PROTOCOL_FTP PROTOCOL_HTTP ACTIVEX FSWATCHER'''.split()
for n in off:
    t, k = re.subn(r'(#\s*define\s+wxUSE_%s\s+)\S+' % n, r'\g<1>0', t)
    assert k, n
d = 'out/%s/wxinc/wx' % sys.argv[1]
os.makedirs(d, exist_ok=True)
if not os.path.isfile(d + '/setup.h') or open(d + '/setup.h').read() != t:
    open(d + '/setup.h', 'w').write(t)
