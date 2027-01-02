#!/usr/bin/env bash
# make-installers.sh [arm32] [arm64]: the installers of Notepad++, DOSBox, MuPDF, legcon, Aura, Python and VLC, with what build.sh here made,
# from what the build script of each made, and their licences (../common/licenses.sh). (7-Zip has an installer of its own:
# ../7zip/build.sh.) Output: out/installers/
set -euo pipefail
H="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; R="$(dirname "$H")"; cd "$H"
[ $# -gt 0 ] || set -- arm32 arm64
O=$H/out/installers; mkdir -p "$O"; export NSISDIR=$H/out/nsis NSISCONFDIR=$H/out/nsis
mk() { "$NSISDIR/makensis" -V2 -WX "$@" && echo "OK   $(stat -c '%s bytes, %n' "$OUT")"; }
for port in "$@"; do
    OUT=$O/npp-7.9.2-pixpsp1-$port-setup.exe SRC=$R/notepadpp/out/$port/Notepad++; "$R/common/licenses.sh" notepadpp $port "$SRC"
    mk -DPORT=$port -DOUT="$OUT" -DSRC="$SRC" -DNPP="$R/notepadpp/out/dl/npp" scripts/notepadpp.nsi
    OUT=$O/dosbox-r4494-pixpsp1-$port-setup.exe SRC=$R/dosbox/out/$port; "$R/common/licenses.sh" dosbox $port "$SRC"
    mk -DPORT=$port -DOUT="$OUT" -DSRC="$SRC" -DDOS="$R/dosbox" scripts/dosbox.nsi
    OUT=$O/mupdf-1.28.7-pixpsp1-$port-setup.exe SRC=$R/mupdf/out/$port/MuPDF; "$R/common/licenses.sh" mupdf $port "$SRC"
    mk -DPORT=$port -DOUT="$OUT" -DSRC="$SRC" scripts/mupdf.nsi
    OUT=$O/legcon-0.1.0-pixpsp1-$port-setup.exe SRC=$R/legcon/out/$port/legcon; "$R/common/licenses.sh" legcon $port "$SRC"
    mk -DPORT=$port -DOUT="$OUT" -DSRC="$SRC" scripts/legcon.nsi
    OUT=$O/aura-0.10.0-pixpsp1-$port-setup.exe SRC=$R/aura/out/$port/Aura; "$R/common/licenses.sh" aura $port "$SRC"
    mk -DPORT=$port -DOUT="$OUT" -DSRC="$SRC" scripts/aura.nsi
    OUT=$O/python-3.9.25-pixpsp1-$port-setup.exe SRC=$R/python/out/$port/Python39; "$R/common/licenses.sh" python $port "$SRC"
    # (the uninstaller takes away what was installed, file by file, and what Python compiled of it)
    U=$H/out/python-$port.nsh; (cd "$SRC"; export LC_ALL=C; find . -type f ! -name '*.pyc' | sort | sed 's#^\./##; s#/#\\#g; s#.*#Delete "$INSTDIR\\&"#'
        find . -type d ! -name __pycache__ | sort -r | sed 's#^\.$##; s#^\./##; s#/#\\#g' | while read -r d; do [ -n "$d" ] || continue
            case $d in Lib*) printf 'Delete "$INSTDIR\\%s\\__pycache__\\*.pyc"\nRMDir "$INSTDIR\\%s\\__pycache__"\n' "$d" "$d" ;; esac; printf 'RMDir "$INSTDIR\\%s"\n' "$d"; done) > "$U"
    mk -DPORT=$port -DOUT="$OUT" -DSRC="$SRC" -DFILES="$U" scripts/python.nsi
    OUT=$O/vlc-3.0.22-pixpsp1-$port-setup.exe SRC=$R/vlc/out/$port/VLC; "$R/common/licenses.sh" vlc $port "$SRC"
    mk -DPORT=$port -DOUT="$OUT" -DSRC="$SRC" scripts/vlc.nsi
done
