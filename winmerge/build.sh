#!/usr/bin/env bash
# build.sh [arm32] [arm64]: WinMerge 2011 (WinMerge without MFC, kept working on Windows XP by Jochen Neubeck) for the ports of PiXPSP1, with
# Microsoft C in a container (../common/ms.sh). The source is fetched once and its commit checked; patches/*.diff go over it.
# Output: out/<port>/WinMerge/       (from the beginning: delete out/src and out/<port> first)
set -euo pipefail
H="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; cd "$H"; . ../common/ms.sh; COMMIT=f208a78d3b74358f2e67de4d6f70ad969e0ec951
[ $# -gt 0 ] || set -- arm32 arm64
G=out/dl/winmerge2011
if [ ! -d $G/.git ]; then
    git init -q $G; git -C $G fetch -q --depth 1 https://github.com/datadiode/winmerge2011.git $COMMIT; git -C $G -c advice.detachedHead=false checkout -q FETCH_HEAD
fi
[ "$(git -C $G rev-parse HEAD)" = $COMMIT ] || { echo "winmerge: $G is not at $COMMIT"; exit 1; }
if [ ! -f out/src/.ready ]; then
    mkdir -p out/src; git -C $G archive HEAD | tar x -C out/src; for p in patches/*.diff; do patch -d out/src -p1 --binary -s < "$p"; done; touch out/src/.ready
fi
python3 src/sources.py
for port in "$@"; do
    D=out/$port/WinMerge; mkdir -p out/$port/obj $D/{Languages,Filters,FileTransforms,PrintTemplates,Docs}
    MSD=winmerge ms $port make -k --no-print-directory -j${CJ:-6} -f src/Makefile
    S=out/src; cp $S/Translations/WinMerge/*.po $D/Languages/; cp $S/Filters/*.flt $S/Filters/FileFilter.tmpl $D/Filters/
    # (the transformations that need nothing else installed)
    for t in LinesNumbered.wsc LinesSorted.wsc gedcom.wsc msxml.wsc msxml-sort.xslt; do cp $S/FileTransforms/$t.FileTransform $D/FileTransforms/$t; done
    cp $S/PrintTemplates/MergeDocPrintTemplate.html.PrintTemplate $D/PrintTemplates/MergeDocPrintTemplate.html
    cp $S/Docs/Users/{CHANGES,Contributors.txt,ReleaseNotes.html} $D/Docs/; cp $S/LICENSE README.PIXP.md $D/
done
