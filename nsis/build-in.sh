# build-in.sh: what build.sh runs in the container of the compiler (Microsoft C under Wine): two stubs (zlib, the one makensis starts with, and solid LZMA) and the plug-ins
export WINEDEBUG=-all
M=/opt/msvc; V=$(ls -d $M/VC/Tools/MSVC/* | tail -1); K=$M/kits; KV=$(ls $K/Include | tail -1); B=$V/bin/Hostx64/$A
w() { printf 'Z:%s' "$1" | tr / '\\'; }
INCLUDE=$(w $V/include); for d in ucrt um shared winrt; do INCLUDE="$INCLUDE;$(w $K/Include/$KV/$d)"; done
export INCLUDE LIB="$(w /sdk/lib/$A);$(w $V/lib/$A)" WINEPATH="$(w $B);$(w $(ls -d $K/bin/*/x64 | tail -1))"
X=; [ $A = arm64 ] || X=msvcrtxp.lib
LIBS="xpcrt.lib msvcrt.lib $X advapi32.lib shell32.lib ole32.lib comdlg32.lib comctl32.lib user32.lib gdi32.lib kernel32.lib uuid.lib"
CF="-nologo -c -MT -O1 -Gy -GS- -W1 -wd4996 -D_WIN32_WINNT=0x0501 -DWINVER=0x0501 -DUNICODE -D_UNICODE -DNSISCALL=__stdcall -D_CRT_SECURE_NO_WARNINGS -D_CRT_NONSTDC_NO_WARNINGS -D_CRT_NON_CONFORMING_SWPRINTFS -IBuildCfg -IBuildCfg/inc -ISource/exehead"
mkdir -p BuildCfg/inc/nsis; cp Contrib/ExDLL/*.h Source/exehead/api.h BuildCfg/inc/nsis/; cp -r build/urelease/config/* BuildCfg/ 2> /dev/null
wineserver -p; wine cmd /c ver > /dev/null 2>&1
T=../nsis; st=0
run() { "$@" > /tmp/log 2>&1 < /dev/null || { echo "FAIL $n: $(echo "$*" | cut -c1-90)"; grep -aE "error|fatal" /tmp/log | tr -d '\r' | cut -c1-240 | sort -u | head -${ERRS:-15}; st=1; return 1; }; }
xp() { perl -e 'open(F, "+<", shift) or die; binmode F; read(F, $h, 4096); $pe = unpack("V", substr($h, 0x3c, 4)); for $at (40, 48) { seek(F, $pe + 24 + $at, 0); print F pack("vv", 5, 1); } close F' "$1"; ls -l "$1" | awk '{print "     " $5, $9}'; }
# build NAME OUT "OPTIONS OF THE COMPILER" "OPTIONS OF THE LINKER" SOURCE...
build() {
    n=$1 out=$2 c=$3 l=$4; shift 4; o=/tmp/o/$n; mkdir -p $o; rm -f "$out"
    for s; do case $s in *.rc) run wine rc.exe -nologo -IBuildCfg -fo "Z:$o/r.res" $s || return ;; *) run wine cl.exe $CF $c -Fo"Z:$o/" $s || return ;; esac; done
    run wine link.exe -nologo -machine:$A -nodefaultlib -opt:ref -opt:icf $l -out:"$out" $(ls $o/*.obj $o/*.res 2> /dev/null | sed 's/^/Z:/') $LIBS && xp "$out"
}
mkdir -p $T/Stubs $T/Plugins/$A-unicode
E=Source/exehead
build stub $T/Stubs/lzma_solid-$A-unicode "-DEXEHEAD -DWIN32_LEAN_AND_MEAN -D_WIN32_IE=0x0500 -DNSIS_COMPRESS_USE_LZMA -DLZMACALL=__fastcall -DNSIS_COMPRESS_WHOLE" \
    "-subsystem:windows -entry:NSISWinMainNOCRT" $E/{bgbg,components,exec,fileform,Main,plugin,Ui,util}.c Source/crc32.c Source/7zip/LZMADecode.c $E/resource.rc
build stubz $T/Stubs/zlib-$A-unicode "-DEXEHEAD -DWIN32_LEAN_AND_MEAN -D_WIN32_IE=0x0500 -DNSIS_COMPRESS_USE_ZLIB -DZEXPORT=__stdcall" \
    "-subsystem:windows -entry:NSISWinMainNOCRT" $E/{bgbg,components,exec,fileform,Main,plugin,Ui,util}.c Source/crc32.c Source/zlib/INFBLOCK.C $E/resource.rc
cp $E/uninst.ico $T/Stubs/uninst
P="-dll -subsystem:windows -entry:DllMain"; C=Contrib; Q=$T/Plugins/$A-unicode
build System   $Q/System.dll "-DSYSTEM_EXPORTS -DSYSTEM_NOCALLBACKS" "$P" $C/System/Source/{Buffers,Plugin,System}.c $C/ExDLL/pluginapi.c
build UserInfo $Q/UserInfo.dll "" "$P" $C/UserInfo/UserInfo.c $C/ExDLL/pluginapi.c
build LangDLL  $Q/LangDLL.dll "" "$P" $C/LangDLL/LangDLL.c $C/ExDLL/pluginapi.c $C/LangDLL/resource.rc
build StartMenu $Q/StartMenu.dll "" "$P" $C/StartMenu/StartMenu.c $C/ExDLL/pluginapi.c $C/StartMenu/StartMenu.rc
build nsExec   $Q/nsExec.dll "" "$P" $C/nsExec/nsexec.c $C/ExDLL/pluginapi.c
build nsDialogs $Q/nsDialogs.dll "" "$P -def:$C/nsDialogs/nsDialogs.def" $C/nsDialogs/{browse,input,nsDialogs,rtl}.c $C/ExDLL/pluginapi.c $C/nsDialogs/dialog.rc
# Modern UI: its scripts, languages and pictures, and the dialogs, which makensis takes out of programs with nothing else
if [ ! -d $T/Contrib/UIs ]; then
    mkdir -p $T/Contrib/UIs; cp -r "$C/Modern UI" "$C/Modern UI 2" "$C/Language files" $C/Graphics $T/Contrib/; cp $C/nsDialogs/nsDialogs.nsh $T/Include/
    for u in default modern modern_headerbmp modern_headerbmpr modern_nodesc modern_smalldesc sdbarker_tiny; do
        ( cd $C/UIs; n=$u; T=../../../nsis; build $u $T/Contrib/UIs/$u.exe "-I../../BuildCfg" "-subsystem:windows -entry:wWinMainCRTStartup" ui.c $u.rc > /tmp/ui.log || cat /tmp/ui.log ); [ -f $T/Contrib/UIs/$u.exe ] || st=1
    done
fi
wineserver -k 2> /dev/null
chown -R $OWN /src/out
exit $st
