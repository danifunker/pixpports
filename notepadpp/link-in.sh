# link-in.sh: the links of build-in.sh (sourced)
X=; [ $A = arm64 ] || X=msvcrtxp.lib
D="$O/Notepad++"; mkdir -p "$D"
L="wine $B/link.exe -nologo -machine:$A -nodefaultlib -opt:ref -opt:icf -ignore:4197"
CRT="libcpmt.lib xpcrt.lib msvcrt.lib $X kernel32.lib user32.lib gdi32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib"
res() { wine $(ls -d $K/bin/*/x64 | tail -1)/rc.exe -nologo $3 -fo "Z:$1" $2 > $O/obj/rc.log 2>&1 < /dev/null || { echo "RC FAIL $2"; tr -d '\r' < $O/obj/rc.log | head; st=1; }; }
# (Microsoft C for ARMv8.0 calls a routine for each interlocked operation; the SDK has four of them)
ILK=
if [ $A = arm64 ]; then
    perl ../../../src/ilkgen.pl > $O/obj/ilk.asm && wine $B/armasm64.exe -nologo "Z:$O/obj/ilk.asm" "Z:$O/obj/ilk.obj" > $O/obj/ilk.log 2>&1 < /dev/null || { tr -d '\r' < $O/obj/ilk.log | head -5; st=1; }
    ILK="Z:$O/obj/ilk.obj"; SE='_set_se_translator=?_set_se_translator@@YAP6AXIPEAU_EXCEPTION_POINTERS@@@ZP6AXI0@Z@Z'
else SE='_set_se_translator=?_set_se_translator@@YAP6AXIPAU_EXCEPTION_POINTERS@@@ZP6AXI0@Z@Z'; fi
# (msvcrt.dll has these under the underscore names alone)
AN=; for n in itoa stricmp strnicmp wcsicmp wcsnicmp; do AN="$AN -alternatename:$n=_$n"; done
( cd scintilla/win32 && res $O/obj/sci/ScintRes.res ScintRes.rc )
res $O/obj/npp/manifest.res ../../../src/manifest.rc -iPowerEditor/src
RES=
for r in $(grep -o '<ResourceCompile Include="[^"]*' $P | sed 's/.*"//' | tr '\\' / | sed 's#^\.\./#PowerEditor/#'); do
    n=$(basename ${r%.rc}); res $O/obj/npp/$n.res $r "-DUNICODE -D_UNICODE -DNDEBUG -i$(dirname $r) $(echo $inc)"; RES="$RES Z:$O/obj/npp/$n.res"
done
lnk() { n=$1; shift; "$@" > "$O/obj/$n.log" 2>&1 < /dev/null || { echo "LINK FAIL $n"; grep -aE "error|warning" "$O/obj/$n.log" | tr -d '\r' | sed 's/referenced in function.*(/ <- (/' | cut -c1-220 | sort -u | head -${LERRS:-40}; st=1; }; }
objs sci $sci | sed 's/^/Z:/' > $O/obj/sci.rsp; objs npp $npp | sed 's/^/Z:/' > $O/obj/npp.rsp
lnk sci $L -dll -entry:_DllMainCRTStartup -def:scintilla/win32/Scintilla.def -out:"Z:$D/SciLexer.dll" -implib:"Z:$O/obj/sci.lib" @"Z:$O/obj/sci.rsp" "Z:$O/obj/sci/ScintRes.res" imm32.lib msimg32.lib $ILK $CRT
# (the versions of XP: the linker writes 6.02 at least for these machines, and XP runs nothing above its own)
xp() { [ ! -f "$1" ] || { perl -e 'open(F, "+<", shift) or die; binmode F; read(F, $h, 4096); $pe = unpack("V", substr($h, 0x3c, 4)); for $at (40, 48) { seek(F, $pe + 24 + $at, 0); print F pack("vv", 5, 1); } close F' "$1"; ls -l "$1" | awk '{print "     " $5, $9}'; }; }
xp "$D/SciLexer.dll"
# the program loads the SciLexer.dll of this hash alone (patches/01-scilexer-hash.diff)
mkdir -p $O/obj/gen; echo "#define PIXP_SCILEXER_SHA256 \"$(sha256sum < "$D/SciLexer.dll" | cut -d' ' -f1)\"" > $O/obj/gen/scilexer_sha256.h
F_npp="$F_npp -I../obj/gen" one npp PowerEditor/src/MISC/Common/verifySignedfile.cpp; echo "Z:$O/obj/npp/verifySignedfile.obj" >> $O/obj/npp.rsp
lnk npp $L -subsystem:windows -entry:wWinMainCRTStartup -out:"Z:$D/notepad++.exe" @"Z:$O/obj/npp.rsp" $RES "Z:$O/obj/npp/manifest.res" comctl32.lib shlwapi.lib oleacc.lib dbghelp.lib version.lib crypt32.lib wintrust.lib sensapi.lib winmm.lib wininet.lib comdlg32.lib uxtheme.lib $ILK $AN "-alternatename:$SE" $CRT
xp "$D/notepad++.exe"
