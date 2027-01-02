#!/usr/bin/env bash
# make-installers.sh [arm32] [arm64]: the installers of Notepad++, DOSBox, MuPDF and legcon, with what build.sh here made,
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
done
