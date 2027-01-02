#!/usr/bin/env bash
# licenses.sh APP PORT DIR: puts the licences of APP and of all that is linked into it in DIR/licenses/ (a file each, and
# README.txt: which is for what). package.sh and ../nsis/make-installers.sh call it: no download goes without them.
set -euo pipefail
R="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"; APP=$1; PORT=$2; L=$3/licenses; rm -rf "$L"; mkdir -p "$L"
one() { # NAME LICENCE FILE
    [ -s "$3" ] || { echo "licenses.sh: $1: no $3" >&2; exit 1; }
    sed 's/\r$//; s/$/\r/' "$3" > "$L/$1.txt"; printf '%-24s %s\r\n' "$1.txt" "$2" >> "$L/README.txt"; }
say() { printf '%s\r\n' "$@" >> "$L/README.txt"; }
C=$(echo "$R"/curl/out/src)
net() { one mbedtls "Mbed TLS 3.6.8: Apache 2.0 or GPL 2 or later" "$(echo $C/mbedtls-*/LICENSE)"; one zlib "zlib 1.3.1: zlib licence" "$(echo $C/zlib-*/LICENSE)"; }
say "Licences of what is in this program:" ""
case $APP in
curl)
    one curl "curl 8.24.0: curl licence (MIT style)" "$(echo $C/curl-*/COPYING)"; net; one nghttp2 "nghttp2 1.72.0: MIT" "$(echo $C/nghttp2-*/COPYING)"
    say "" "curl-ca-bundle.crt is Mozilla's list of certificate authorities, from curl.se/ca: Mozilla Public License 2.0," "https://www.mozilla.org/MPL/2.0/" ;;
ffmpeg)
    F=$(echo "$R"/ffmpeg/out/src/*/)
    one ffmpeg "FFmpeg 8.1.4, as built here: LGPL 3 or later" $F/COPYING.LGPLv3; one gpl-3.0 "GPL 3, which the LGPL 3 refers to" $F/COPYING.GPLv3; net ;;
mupdf)
    M=$(echo "$R"/mupdf/out/src/*/); T=$M/thirdparty
    one mupdf "MuPDF 1.28.7: GNU Affero GPL 3" $M/COPYING; one freetype "FreeType: FreeType licence" $T/freetype/docs/FTL.TXT
    one jbig2dec "jbig2dec: GNU Affero GPL 3" $T/jbig2dec/LICENSE; one lcms2 "Little CMS 2: MIT" $T/lcms2/LICENSE
    one libjpeg "Independent JPEG Group's library: see its README, legal issues" $T/libjpeg/README; one openjpeg "OpenJPEG: BSD" $T/openjpeg/LICENSE
    one mujs "MuJS: ISC" $T/mujs/COPYING; one droid-font "Droid Sans Fallback: Apache 2.0" $T/gumbo-parser/COPYING
    one zlib "zlib: zlib licence" $T/zlib/LICENSE; one noto-fonts "Noto fonts: SIL Open Font License" $M/resources/fonts/noto/COPYING
    say "" "The fonts of URW++ (the 14 of PDF) are under the GNU Affero GPL 3 too, with its exception for documents." ;;
aura)
    A="$R"/aura/out/src/aura; F=$A/assets/fonts
    one aura "Aura 0.10.0: MIT" $A/LICENSE; one quickjs-ng "QuickJS-ng: MIT" $A/third_party/quickjs/LICENSE
    one mbedtls "Mbed TLS 4: Apache 2.0 or GPL 2 or later" $A/third_party/mbedtls/LICENSE
    one liberation "Liberation fonts, here Aura Sans, Serif and Mono: SIL Open Font License" $F/liberation/LICENSE
    one inter "Inter: SIL Open Font License" $F/inter/LICENSE.txt; one dejavu "DejaVu Sans: Bitstream Vera licence" $F/dejavu/LICENSE
    one noto-emoji "Noto Emoji: SIL Open Font License" $F/notoemoji/OFL.txt; one noto-sans-cjk "Noto Sans SC and KR: SIL Open Font License" $F/notosanscjk/OFL.txt
    one twemoji "Twemoji Mozilla: Apache 2.0, pictures CC BY 4.0" $F/twemoji/LICENSE.md; one twemoji-attribution "Twemoji: whose pictures they are" $F/twemoji/ATTRIBUTION.txt
    say "" "assets/net/aura-roots.bin is made from Mozilla's list of certificate authorities: Mozilla Public License 2.0," "https://www.mozilla.org/MPL/2.0/" ;;
python)
    P="$R"/python/out/src; one python "Python 3.9.25: PSF licence, and what its parts are under" $P/Python-3.9.25/LICENSE
    one openssl "OpenSSL 3.5.10: Apache 2.0" "$R"/python/out/$PORT/ssl/LICENSE.txt; one xz "liblzma 5.8.5: 0BSD" $P/xz-5.8.5/COPYING
    one bzip2 "bzip2 1.0.8: BSD style" $P/bzip2-1.0.8/LICENSE; one libffi "libffi 3.8.3: MIT" $P/libffi-3.8.3/LICENSE; one zlib "zlib 1.3.1: zlib licence" $P/zlib-1.3.1/LICENSE
    say "" "SQLite 3.55.0 is in the public domain: https://www.sqlite.org/copyright.html" "pip and setuptools, in Lib\\ensurepip: MIT, in their wheels"
    say "cacert.pem is Mozilla's list of certificate authorities, from curl.se/ca: Mozilla Public License 2.0," "https://www.mozilla.org/MPL/2.0/" ;;
vlc)
    V="$R"/vlc/out/src; one vlc "VLC 3.0.22: GPL 2 or later" $V/vlc-3.0.22/COPYING; one libvlc "libvlc, libvlccore and many plugins: LGPL 2.1 or later" $V/vlc-3.0.22/COPYING.LIB
    one ffmpeg "FFmpeg 4.4.5, as built here: LGPL 2.1 or later" "$R"/vlc/out/ffsrc/ffmpeg-4.4.5/COPYING.LGPLv2.1; one libdvbpsi "libdvbpsi 1.3.3: LGPL 2.1 or later" $V/libdvbpsi-1.3.3/COPYING
    one freetype "FreeType 2.13.1: FreeType licence or GPL 2; here GPL 2" $V/freetype-2.13.1/docs/GPLv2.TXT; one zlib "zlib 1.3.1: zlib licence" "$(echo $C/zlib-*/LICENSE)"
    say "" "VLC and its cone are trade marks of VideoLAN. This is an unofficial build." ;;
sqlite)
    { echo "SQLite is in the public domain: https://www.sqlite.org/copyright.html"; echo; sed -n '1,/^\*\//p' "$R"/sqlite/out/$PORT/SQLite/sqlite3ext.h; } > "$L/.t"
    one sqlite "SQLite 3.55.0: public domain" "$L/.t"; rm "$L/.t"; one zlib "zlib 1.3.1: zlib licence" "$(echo $C/zlib-*/LICENSE)" ;;
windirstat) one windirstat "WinDirStat 1.1.2: GPL 2" "$R"/windirstat/out/src/windirstat/res/license.txt ;;
winmerge)
    W="$R"/winmerge/out/src; one winmerge "WinMerge 2011: GPL 2 or later" $W/LICENSE; one pcre "PCRE: BSD" $W/Externals/pcre/LICENCE
    one editorconfig "EditorConfig C core: BSD" $W/Externals/editorconfig-core-c/LICENSE ;;
frhed) one frhed "frhed 1.0.25: GPL 2 or later" "$R"/frhed/out/src/LICENSE ;;
prochacker)
    P="$R"/prochacker/out/src; one prochacker "Process Hacker 2.39: GPL 3 or later, with an exception" $P/LICENSE.txt; one parts "its parts by others (PCRE2, Mini-XML, SHA and MD5)" $P/COPYRIGHT.txt ;;
git)
    G="$R"/git/out; one git "Git 2.98.0: GPL 2" $G/$PORT/src/git-2.98.0/COPYING; one busybox "BusyBox (sh.exe, bash.exe, busybox.exe): GPL 2" "$R"/busybox/out/$PORT/busybox/LICENSE.txt
    one putty "plink, pscp, Pageant and PuTTYgen, of PuTTY 0.83: MIT" $G/putty/LICENCE; one curl "curl 8.24.0: curl licence (MIT style)" "$(echo $C/curl-*/COPYING)"; net; one nghttp2 "nghttp2 1.72.0: MIT" "$(echo $C/nghttp2-*/COPYING)"
    say "" "curl-ca-bundle.crt is Mozilla's list of certificate authorities, from curl.se/ca: Mozilla Public License 2.0," "https://www.mozilla.org/MPL/2.0/" ;;
pixpmon) one pixpmon "PiXPMon 1.0: MIT, with the notice of openprocmon" "$R"/pixpmon/LICENSE.txt ;;
filezilla)
    F="$R"/filezilla/out/src; one filezilla "FileZilla 3.9.0.5: GPL 2 or later" $F/filezilla/COPYING; one putty "fzsftp and fzputtygen, of FileZilla 3.39.0, from PuTTY: MIT" $F/filezilla/src/putty/COPYING
    one wxwidgets "wxWidgets 3.0.5: wxWindows licence" $F/wxWidgets-3.0.5/docs/licence.txt; one lgpl-2.1 "GnuTLS 3.8.9, and libidn 1.42: LGPL 2.1 or later" $F/gnutls-3.8.9/COPYING.LESSERv2
    one lgpl-3.0 "GMP 6.3.0 and Nettle 3.10.1: LGPL 3 or later" $F/gmp-6.3.0/COPYING.LESSERv3
    one zlib "zlib: zlib licence; libpng and Expat have like ones, in the source" "$(echo $C/zlib-*/LICENSE)"; say "" "SQLite is in the public domain. TinyXML: zlib licence." ;;
busybox) one busybox "BusyBox, busybox-w32: GPL 2" "$(echo "$R"/busybox/out/$PORT/src/*/LICENSE)" ;;
legcon)
    one legcon "legcon: GNU Affero GPL 3" "$R"/common/agpl-3.0.txt
    python3 "$R"/common/crate-licenses.py "$R"/legcon/out/src $([ $PORT = arm64 ] && echo aarch64 || echo thumbv7a)-pc-windows-msvc > "$L/crates.txt"
    say "crates.txt               the Rust packages in it, each with its licence, and those of the Rust library" ;;
7zip) one 7zip "7-Zip 26.07: LGPL, with the unRAR restriction; BSD for some files" "$R"/7zip/out/$PORT/7-Zip/License.txt ;;
notepadpp)
    N="$R"/notepadpp/out/dl; one notepadpp "Notepad++ 7.9.2: GPL 2 or later" $N/npp/LICENSE; one scintilla "Scintilla: its own licence (MIT style)" $N/npp/scintilla/License.txt; one boost "Boost: Boost Software License 1.0" $N/boost/LICENSE_1_0.txt ;;
dosbox) one dosbox "DOSBox: GPL 2 or later" "$R"/dosbox/COPYING; one sdl "SDL 1.2.15: LGPL 2.1" "$R"/sdl12/COPYING ;;
*) echo "licenses.sh: $APP?" >&2; exit 1 ;;
esac
