# build-in.sh: what build.sh runs in the container of the compiler (Microsoft C under Wine), in the source of one port
export WINEDEBUG=-all
M=/opt/msvc; V=$(ls -d $M/VC/Tools/MSVC/* | tail -1); K=$M/kits; KV=$(ls $K/Include | tail -1)
w() { printf 'Z:%s' "$1" | tr / '\\'; }
INCLUDE=$(w $V/include); for d in ucrt um shared winrt; do INCLUDE="$INCLUDE;$(w $K/Include/$KV/$d)"; done
mkdir -p /tmp/lib; cp /sdk/lib/$A/hhctrl.lib /tmp/lib/htmlhelp.lib      # (the same import library by the name of Microsoft's SDK)
export INCLUDE LIB="$(w /tmp/lib);$(w /sdk/lib/$A);$(w $V/lib/$A)" WINEPATH="$(w $V/bin/Hostx64/$A);$(w $(ls -d $K/bin/*/x64 | tail -1))"
# (XP as the oldest Windows, so that 7-Zip looks newer calls up at run time; no warnings as errors: they are of other headers)
export CL="-DZ7_WIN32_WINNT_MIN=0x0501 -D_WIN32_WINNT=0x0501 -DWINVER=0x0501" _CL_="-W3 -WX- -Zc:threadSafeInit- -wd4996"
if [ $A = arm64 ]; then X='Z:\tmp\lib\xadd.obj'; else X='msvcrtxp.lib -alternatename:??__C@YAXPAX0IIP6AX00@ZP6AX0@Z@Z=pixp_vec_copy'; fi
( cd /src/src; wine $V/bin/Hostx64/$A/cl.exe -nologo -c -MT -GS- -EHsc -Fo'Z:\tmp\lib\compat.obj' compat.cpp && { [ $A = arm ] || wine $V/bin/Hostx64/$A/armasm64.exe -nologo xadd.asm 'Z:\tmp\lib\xadd.obj'; } ) > /tmp/lib.log 2>&1 < /dev/null || { cat /tmp/lib.log; exit 1; }
export _LINK_="-nodefaultlib Z:\\tmp\\lib\\compat.obj libcpmt.lib xpcrt.lib msvcrt.lib $X kernel32.lib gdi32.lib uuid.lib"
# (7-Zip's LZMA decoder in assembly for ARM64, which build.sh made with clang, in every directory that wants it)
if [ $A = arm64 ]; then for d in CPP/7zip/{UI/Console,UI/GUI,UI/FileManager,UI/Explorer,Bundles/Format7zF,Bundles/SFXCon,Bundles/SFXWin}; do
    mkdir -p $d/$A; cp LzmaDecOpt.obj $d/$A/; done; fi
NM="wine $V/bin/Hostx64/$A/nmake.exe -nologo PLATFORM=$A NUMBER_OF_PROCESSORS=4"
wineserver -p; wine cmd /c ver > /dev/null 2>&1
export NM
one() { ( cd $1 && $NM $2 ) > /tmp/$(echo $1 | tr / _).log 2>&1 < /dev/null && echo "ok   $1" || { echo "FAIL $1"; tr -d '\r' < /tmp/$(echo $1 | tr / _).log | grep -E "error|fatal|unresolved" | sort -u | head -${ERRS:-25}; exit 1; }; }
export -f one
printf '%s\n' CPP/7zip/{UI/Console,UI/GUI,UI/FileManager,UI/Explorer,Bundles/Format7zF,Bundles/SFXCon,Bundles/SFXWin} C/Util/{7zipInstall,7zipUninstall} |
    xargs -P 3 -I{} bash -c 'one {}'; st=$?
# (the versions of XP: the linker writes 6.02 at least for these machines, and XP runs nothing above its own)
find . -path "*/$A/*" -type f \( -name "*.exe" -o -name "*.dll" -o -name "*.sfx" \) | while read f; do
    perl -e 'open(F, "+<", shift) or die; binmode F; read(F, $h, 4096); $pe = unpack("V", substr($h, 0x3c, 4)); for $at (40, 48) { seek(F, $pe + 24 + $at, 0); print F pack("vv", 5, 1); } close F' $f
    ls -l $f | awk '{print "     " $5, $9}'
done
wineserver -k 2> /dev/null
chown -R $OWN /src/out
exit $st
