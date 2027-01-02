# ms-in.sh COMMAND...: in the container of ms.sh: the tools by their names (cl, link, lib, rc, ml), then COMMAND.
#   cl -Fo<object> ... SOURCE     paths may be Unix ones (absolute, under /src)
#   xplink -out:FILE ...          link, with the C run-time and the small things every program needs; the image gets the versions of XP
export WINEDEBUG=-all
M=/opt/msvc; V=$(ls -d $M/VC/Tools/MSVC/* | tail -1); K=$M/kits; KV=$(ls $K/Include | tail -1); B=$V/bin/Hostx64/$A; KB=$(ls -d $K/bin/*/x64 | tail -1)
w() { printf 'Z:%s' "$1" | tr / '\\'; }
INCLUDE=$(w $V/include); for d in ucrt um shared winrt; do INCLUDE="$INCLUDE;$(w $K/Include/$KV/$d)"; done
export INCLUDE LIB="$(w /sdk/lib/$A);$(w $V/lib/$A)" WINEPATH="$(w $B);$(w $KB)" B KB A
T=/tmp/msbin; mkdir -p $T /tmp/msobj
# (an argument that is an absolute Unix path gets its drive, lest it is an option)
cat > $T/run <<'X'
#!/bin/bash
t=$1; shift; a=()
for x; do case $x in /src/*|/tmp/*|/sdk/*) x="Z:$x" ;; -I/*|-i/*) x="${x:0:2}Z:${x:2}" ;; -Fo/*|-Fi/*|-Fp/*|-FI/*|-fo/*) x="${x:0:3}Z:${x:3}" ;; -out:/*|-def:/*) x="${x:0:5}Z:${x:5}" ;; -implib:/*|-libpath:/*|-manifest:/*) x="${x%%:*}:Z:${x#*:}" ;; @/*) x="@Z:${x:1}" ;; esac; a+=("$x"); done
exec wine "$t" "${a[@]}" < /dev/null
X
for t in cl link lib armasm64 armasm dumpbin; do printf '#!/bin/bash\nexec %s/run %s/%s.exe "$@"\n' $T $B $t > $T/$t; done
for t in rc midl mt; do printf '#!/bin/bash\nexec %s/run %s/%s.exe "$@"\n' $T $KB $t > $T/$t; done
cat > $T/xplink <<'X'
#!/bin/bash
# (Microsoft C for ARMv8.0 calls a routine for each interlocked operation; msvcrt.dll has some C names under the underscore only)
X=; [ $A = arm64 ] || X=msvcrtxp.lib
AN=(); for n in itoa stricmp strnicmp wcsicmp wcsnicmp; do AN+=(-alternatename:$n=_$n); done
ILK=; [ $A != arm64 ] || ILK=/tmp/msobj/ilk.obj
out=; for x; do case $x in -out:*) out=${x#-out:} ;; esac; done
link -nologo -machine:$A -nodefaultlib -opt:ref -opt:icf -ignore:4197 "$@" $ILK "${AN[@]}" libcpmt.lib xpcrt.lib msvcrt.lib $X kernel32.lib user32.lib gdi32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib > "$out.log" 2>&1 ||
    { echo "LINK FAIL $out"; grep -aE "error|warning" "$out.log" | tr -d '\r' | sed 's/referenced in function.*(/ <- (/' | cut -c1-240 | sort -u | head -${LERRS:-40}; exit 1; }
# (the versions of XP: the linker writes 6.02 at least for these machines, and XP runs nothing above its own)
perl -e 'open(F, "+<", shift) or die; binmode F; read(F, $h, 4096); $pe = unpack("V", substr($h, 0x3c, 4)); for $at (40, 48) { seek(F, $pe + 24 + $at, 0); print F pack("vv", 5, 1); } close F' "$out"
echo "OK   $(stat -c %s "$out") bytes, $out"
X
# ccx LOGNAME cl-arguments: cl, its output shown when it fails
cat > $T/ccx <<'X'
#!/bin/bash
o=$1; s=$2; shift 2
cl "$@" -Fo$o $s > $o.log 2>&1 || { rm -f $o; echo "CC FAIL $s"; grep -m${ERRS:-4} -aE "error|fatal" $o.log | tr -d '\r' | sed 's#Z:\\src\\##' | cut -c1-260; exit 1; }
X
chmod +x $T/*; export PATH=$T:$PATH
if [ $A = arm64 ]; then perl /src/notepadpp/src/ilkgen.pl > /tmp/msobj/ilk.asm && armasm64 -nologo /tmp/msobj/ilk.asm /tmp/msobj/ilk.obj > /tmp/msobj/ilk.log 2>&1 || { cat /tmp/msobj/ilk.log; exit 1; }; fi
wineserver -p; wine cmd /c ver > /dev/null 2>&1
"$@"; st=$?
wineserver -k 2> /dev/null
find . -user 0 -exec chown -h "$OWN" {} + 2> /dev/null
exit $st
