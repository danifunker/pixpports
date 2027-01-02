#!/usr/bin/env bash
# make-installers.sh [arm32] [arm64]: the installers of the programs, with what build.sh here made,
# from what the build script of each made, and their licences (../common/licenses.sh). (7-Zip has an installer of its own:
# ../7zip/build.sh.) Output: out/installers/      APPS="winmerge frhed": of these alone
set -euo pipefail
H="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; R="$(dirname "$H")"; cd "$H"
[ $# -gt 0 ] || set -- arm32 arm64
O=$H/out/installers; mkdir -p "$O"; export NSISDIR=$H/out/nsis NSISCONFDIR=$H/out/nsis
mk() { "$NSISDIR/makensis" -V2 -WX "$@" && echo "OK   $(stat -c '%s bytes, %n' "$OUT")"; }
want() { [ -z "${APPS:-}" ] || [[ " $APPS " == *" $1 "* ]]; }
# a program that is one directory and a shortcut (scripts/app.nsi): ID VERSION DIRECTORY NAME PROGRAM LICENCE-FILE PUBLISHER ABOUT
app() {
    want $1 || return 0; OUT=$O/$1-$2-pixpsp1-$port-setup.exe SRC=$R/$1/out/$port/$3; "$R/common/licenses.sh" $1 $port "$SRC"
    # (the uninstaller takes away what was installed, file by file)
    local u=$H/out/$1-$port.nsh; (cd "$SRC"; export LC_ALL=C; find . -type f ! -name '*.log' | sort | sed 's#^\./##; s#/#\\#g; s#.*#Delete "$INSTDIR\\&"#'
        find . -mindepth 1 -type d | sort -r | sed 's#^\./##; s#/#\\#g; s#.*#RMDir "$INSTDIR\\&"#') > "$u"
    mk -DPORT=$port -DOUT="$OUT" -DSRC="$SRC" -DFILES="$u" -DVER="$2" "-DAPP=$4" "-DEXE=$5" "-DLICENSE=$SRC/$6" "-DPUBLISHER=$7 (PiXPSP1 port: pixpports)" "-DABOUT=$8" scripts/app.nsi
}
for port in "$@"; do
    app sqlite 3.55.0 SQLite SQLite sqlite3.exe licenses/sqlite.txt "SQLite" "The shell sqlite3, sqldiff, the library and its headers."
    app windirstat 1.1.2 WinDirStat WinDirStat windirstat.exe licenses/windirstat.txt "WinDirStat" "Shows what fills a disk."
    app winmerge 2011 WinMerge WinMerge WinMergeU.exe licenses/winmerge.txt "WinMerge 2011" "Compares and merges files and folders."
    app frhed 1.0.25 frhed frhed frhed.exe licenses/frhed.txt "frhed" "Shows and edits the bytes of a file."
    app prochacker 2.39 ProcessHacker "Process Hacker" ProcessHacker.exe licenses/prochacker.txt "Process Hacker" "Processes, services and connections of this computer."
    app filezilla 3.9.0.5 FileZilla FileZilla filezilla.exe licenses/filezilla.txt "FileZilla" "Files of other machines by FTP, FTPS and SFTP."
    app git 2.98.0 Git "Git Bash" git-bash.cmd licenses/git.txt "Git, BusyBox and PuTTY" "Git, and a shell with the tools of Unix."
    app pixpmon 1.0 pixpmon PiXPMon pixpmon.exe licenses/pixpmon.txt "pixpports" "Shows what programs do with the registry and files."
    [ -z "${APPS:-}" ] || [[ " $APPS " =~ \ (npp|dosbox|mupdf|legcon|aura|python|vlc)\  ]] || continue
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
