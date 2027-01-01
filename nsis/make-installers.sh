#!/usr/bin/env bash
# make-installers.sh [arm32] [arm64]: the installers of Notepad++ and DOSBox, with what build.sh here made, from what
# ../notepadpp/build.sh and ../dosbox/build-sdk.sh made. (7-Zip has an installer of its own: ../7zip/build.sh.)
# Output: out/installers/
set -euo pipefail
H="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; R="$(dirname "$H")"; cd "$H"
[ $# -gt 0 ] || set -- arm32 arm64
O=$H/out/installers; mkdir -p "$O"; export NSISDIR=$H/out/nsis NSISCONFDIR=$H/out/nsis
mk() { "$NSISDIR/makensis" -V2 -WX "$@" && echo "OK   $(stat -c '%s bytes, %n' "$OUT")"; }
for port in "$@"; do
    OUT=$O/npp-7.9.2-pixpsp1-$port-setup.exe
    mk -DPORT=$port -DOUT="$OUT" -DSRC="$R/notepadpp/out/$port/Notepad++" -DNPP="$R/notepadpp/out/dl/npp" scripts/notepadpp.nsi
    OUT=$O/dosbox-r4494-pixpsp1-$port-setup.exe
    mk -DPORT=$port -DOUT="$OUT" -DSRC="$R/dosbox/out/$port" -DDOS="$R/dosbox" scripts/dosbox.nsi
done
