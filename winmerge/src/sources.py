# sources.py: the lists of files to compile, out of WinMerge's own project files (whose names differ from the files' in case)
import os, re
S = 'out/src/'


def real(base, rel):
    p = base
    for c in rel.replace('\\', '/').split('/'):
        if c not in ('.', '..'):
            c = next(x for x in os.listdir(S + p) if x.lower() == c.lower())
        p += '/' + c
    return os.path.normpath(p)


for project, out, strip in (('Src/Merge.vcxproj', 'sources.txt', 'Src/'), ('Externals/pcre/Win32/pcre.vcxproj', 'pcre.txt', ''),
                            ('Externals/editorconfig-core-c/Win32/editorconfig-core-c.vcxproj', 'ec.txt', '')):
    text = open(S + project, encoding='utf-8-sig').read()
    files = [real(os.path.dirname(project), f)[len(strip):] for f in re.findall(r'ClCompile Include="([^"]+)"', text)]
    with open('out/' + out, 'w') as f:
        f.write('\n'.join(files) + '\n')
