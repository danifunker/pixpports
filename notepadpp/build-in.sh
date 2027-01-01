# build-in.sh: what build.sh runs in the container of the compiler (Microsoft C under Wine), in the source of one port
export WINEDEBUG=-all
M=/opt/msvc; V=$(ls -d $M/VC/Tools/MSVC/* | tail -1); K=$M/kits; KV=$(ls $K/Include | tail -1); B=$V/bin/Hostx64/$A
w() { printf 'Z:%s' "$1" | tr / '\\'; }
INCLUDE=$(w $V/include); for d in ucrt um shared winrt; do INCLUDE="$INCLUDE;$(w $K/Include/$KV/$d)"; done
export INCLUDE LIB="$(w /sdk/lib/$A);$(w $V/lib/$A)" WINEPATH="$(w $B);$(w $(ls -d $K/bin/*/x64 | tail -1))" B O
BASE="-nologo -c -MT -O2 -Gy -GS- -GF -Zc:threadSafeInit- -W1 -wd4996 -DNDEBUG -DWIN32 -D_WINDOWS -D_WIN32_WINNT=0x0501 -DWINVER=0x0501 -D_CRT_SECURE_NO_WARNINGS -D_CRT_NONSTDC_NO_WARNINGS"
# Scintilla: SciLexer.dll, as scintilla/win32/scintilla.mak with boostregex/nppSpecifics.mak builds it
export F_sci="$BASE -FIstring -FIstring_view -FImemory -FIstdexcept -FIvector -FIalgorithm -FImap -EHsc -std:c++17 -D_SCL_SECURE_NO_WARNINGS -D_CRT_SECURE_CPP_OVERLOAD_STANDARD_NAMES=1 -D_SILENCE_ALL_CXX17_DEPRECATION_WARNINGS -DSCI_LEXER -DSCI_OWNREGEX -DBOOST_ALL_NO_LIB -DBOOST_REGEX_NO_FASTCALL -Iscintilla/include -Iscintilla/src -Iscintilla/lexlib -I../../dl/boost"
# Notepad++, as PowerEditor/visual.net/notepadPlus.vcxproj builds it
P=PowerEditor/visual.net/notepadPlus.vcxproj
inc=$(grep -m1 -o '<AdditionalIncludeDirectories>[^<]*' $P | sed 's/.*>//; s/;%.*//' | tr '\\' / | tr ';' '\n' | sed 's#^\.\./\.\./scintilla#scintilla#; s#^\.\./#PowerEditor/#; s#^#-I#' | tr '\n' ' ')
export F_npp="$BASE -DUNICODE -D_UNICODE -EHa -Zc:strictStrings -permissive- -D_USE_64BIT_TIME_T -DTIXML_USE_STL -DTIXMLA_USE_STL -D_CRT_NON_CONFORMING_SWPRINTFS=1 -D_CRT_NON_CONFORMING_WCSTOK $inc"
mkdir -p $O/obj/sci $O/obj/npp
for g in sci npp; do v=F_$g; [ "$(cat $O/obj/$g/flags 2> /dev/null)" = "${!v}" ] || { rm -f $O/obj/$g/*.obj; echo "${!v}" > $O/obj/$g/flags; }; done
one() {
    g=$1; s=$2; o=$O/obj/$g/$(basename ${s%.*}); v=F_$g
    wine $B/cl.exe ${!v} -Fo"Z:$o.obj" $s > $o.log 2>&1 < /dev/null || { rm -f $o.obj; echo "CC FAIL $s"; grep -m${ERRS:-4} -E "error|fatal" $o.log | tr -d '\r' | cut -c1-260; }
}
export -f one
sci="$(ls scintilla/src/*.cxx scintilla/lexlib/*.cxx scintilla/lexers/*.cxx scintilla/boostregex/*.cxx) scintilla/win32/HanjaDic.cxx scintilla/win32/PlatWin.cxx scintilla/win32/ScintillaWin.cxx scintilla/win32/ScintillaDLL.cxx $(ls ../../dl/boost/libs/regex/src/*.cpp | grep -v icu.cpp) ../../../src/compat.cpp"
npp="$(grep -o '<ClCompile Include="[^"]*' $P | sed 's/.*"//' | tr '\\' / | sed 's#^\.\./#PowerEditor/#' | grep -v verifySignedfile.cpp) ../../../src/compat.cpp"
wineserver -p; wine cmd /c ver > /dev/null 2>&1
objs() { g=$1; shift; for s; do echo $O/obj/$g/$(basename ${s%.*}).obj; done; }
todo() { g=$1; shift; for s; do o=$O/obj/$g/$(basename ${s%.*}).obj; [ -f $o ] && [ $o -nt $s ] || echo "$g $s"; done; }
{ todo sci $sci; todo npp $npp; } > /tmp/todo; echo ">> $A: $(wc -l < /tmp/todo) to compile"
xargs -r -P $CJ -L1 bash -c 'one "$0" "$1"' < /tmp/todo
st=0; for o in $(objs sci $sci) $(objs npp $npp); do [ -f $o ] || st=1; done
[ $st = 1 ] || . /src/link-in.sh
wineserver -k 2> /dev/null
chown -R $OWN /src/out
exit $st
