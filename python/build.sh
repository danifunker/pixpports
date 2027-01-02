#!/usr/bin/env bash
# build.sh [arm32] [arm64]: Python 3.9.25 for the ports of PiXPSP1, with OpenSSL 3.5, SQLite, zlib, bzip2, xz and libffi.
# The sources are fetched once and checked; patches/ has what Windows XP needs (Python 3.9 itself wants Windows 8.1),
# src/ the functions of newer Windows and C run-times that it calls. It is built by clang and the libraries of
# ruststdwinnt4 (see ../common/nt4cc.sh). Output: out/<port>/Python39/.      CLEAN=1: from the beginning; CJ=6: compiles at once
set -euo pipefail
H="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; cd "$H"; . ../common/nt4cc.sh
V=3.9.25 PY=Python-3.9.25 SSL=openssl-3.5.10 SQ=sqlite-amalgamation-3550000 BZ=bzip2-1.0.8 XZ=xz-5.8.5 FFI=libffi-3.8.3 Z=zlib-1.3.1
G=https://github.com
fetch out/dl/$PY.tar.xz https://www.python.org/ftp/python/$V/$PY.tar.xz 00e07d7c0f2f0cc002432d1ee84d2a40dae404a99303e3f97701c10966c91834
fetch out/dl/$SSL.tar.gz $G/openssl/openssl/releases/download/$SSL/$SSL.tar.gz 809c73022dfbda5dc7c6c6908cb838d59cbbace61c02f4e6b5cbf0b3c456ca03
fetch out/dl/sqlite.zip https://www.sqlite.org/2026/$SQ.zip c3408626159420e3096ff78825648787eb92e3e1250ecbae1ea096cfeb1fd782
fetch out/dl/$BZ.tar.gz https://sourceware.org/pub/bzip2/$BZ.tar.gz ab5a03176ee106d3f0fa90e381da478ddae405918153cca248e682cd0c4a2269
fetch out/dl/$XZ.tar.gz $G/tukaani-project/xz/releases/download/v${XZ#*-}/$XZ.tar.gz 7393bd41ebac79c9817547f27b599a55db5574978f5902453f5a9e6665fec789
fetch out/dl/$FFI.tar.gz $G/libffi/libffi/releases/download/v${FFI#*-}/$FFI.tar.gz ec4eced49619165c5a18a66b00a0a501250e74eb1b0e7b6547c8beabf95a98e2
fetch out/dl/$Z.tar.xz $G/madler/zlib/releases/download/v${Z#*-}/$Z.tar.xz 38ef96b8dfe510d42707d9c781877914792541133e1870841463bfa73f883e32
S=out/src; [ -z "${CLEAN:-}" ] || rm -rf $S out/arm32/obj out/arm64/obj
if [ ! -f $S/.ready ]; then
    rm -rf $S; mkdir -p $S; for t in $PY.tar.xz $BZ.tar.gz $XZ.tar.gz $FFI.tar.gz $Z.tar.xz; do tar xf out/dl/$t -C $S; done; unzip -q out/dl/sqlite.zip -d $S
    for p in patches/*.diff; do patch -d $S -p1 -s < "$p"; done; touch $S/.ready
fi
P=$S/$PY
vcx() { python3 -I -c 'import re,sys; print("\n".join(sys.argv[2]+"/"+x.replace("\\","/")[3:] for x in re.findall(r"ClCompile Include=\"(\.\.\\[^\"]+\.c)\"", open(sys.argv[2]+"/PCbuild/"+sys.argv[1]+".vcxproj").read())))' $1 $P; }  # the C files of a project of Python's
WARN="-w -Wno-error=implicit-int -Wno-error=int-conversion -Wno-error=incompatible-function-pointer-types"
B="-O2 -DNDEBUG -fno-strict-aliasing -ffp-contract=off -include $H/src/pyxp.h -I$H/src -I$H/../common/xp -I$H/../common/xp/wrap $WARN"
implib() { # DLL FUNCTION...: an import library (and the list for link_exe) of a DLL of XP's that the tools have none of
    local d=$1 m=arm64; shift; [ $NT4_ARCH = xp-arm64 ] || m=arm
    [ -f $DEFS/$d.def ] || { echo "LIBRARY $d.dll"; echo EXPORTS; printf '    %s\n' "$@"; } > $DEFS/$d.def
    [ -f $O/lib/$d.lib ] || llvm-lib-18 /nologo /machine:$m /def:$DEFS/$d.def /out:$O/lib/$d.lib
}
exports() { # FILE DLL: what a DLL of ours has, for link_exe's check
    { echo "LIBRARY $2.dll"; echo EXPORTS; llvm-readobj-18 --coff-exports $1 | sed -n 's/^ *Name: \(..*\)/    \1/p'; } > $DEFS/$2.def
}
pyd() { # MODULE LIBRARIES...: DLLs/MODULE.pyd from its project's files (F: more flags)
    local m=$1 p=$1; shift; ( cc_all $O/obj/m/$m "$M ${F:-}" $(vcx $p)
    link_exe ${D:-$A/DLLs}/$m.pyd -Xlinker -dll -Xlinker -export:PyInit_$m -Xlinker -implib:$O/obj/$m.lib $ARMRT $O/obj/dll/src_dllmain.obj $O/obj/m/$m/*.obj $O/lib/python39.lib "$@" $SYS ) || ${KEEP:-exit 1}     # (KEEP=true: on to the next)
}
local_lib() {
    local X=$S/$XZ/src/liblzma a=aarch64; W=64 NOSEH=; [ $1 = arm64 ] || a=arm W=32 NOSEH="-DSQLITE_OMIT_SEH -DDONT_USE_SEH"     # (clang has no __try for 32-bit ARM)
    cc_all $O/obj/sqlite3 "$B -DSQLITE_ENABLE_FTS4 -DSQLITE_ENABLE_FTS5 -DSQLITE_ENABLE_RTREE -DSQLITE_ENABLE_JSON1 -DSQLITE_DISABLE_INTRINSIC $NOSEH" $S/$SQ/sqlite3.c; archive $O/lib/sqlite3.lib $O/obj/sqlite3
    cc_all $O/obj/bz2 "$B" $S/$BZ/{blocksort,bzlib,compress,crctable,decompress,huffman,randtable}.c; archive $O/lib/bz2.lib $O/obj/bz2
    cc_all $O/obj/lzma "$B -DHAVE_CONFIG_H -I$H/src/xz -I$S/$XZ/src/common $(printf -- "-I$X/%s " api common check lz rangecoder lzma delta simple)" $(ls $X/{common,check,lz,lzma,rangecoder,delta,simple}/*.c | grep -vE 'tablegen|crc32_small|crc64_small|_x86|crc32_arm|crc32_loong|fastpos_tablegen|common_cpu|_mt\.c|outqueue|hardware_cputhreads'); archive $O/lib/lzma.lib $O/obj/lzma
    sed "s/@VERSION@/${FFI#*-}/; s/@TARGET@/ARM/; s/@HAVE_LONG_DOUBLE@/0/; s/@FFI_EXEC_TRAMPOLINE_TABLE@/0/; s/@FFI_VERSION_STRING@/${FFI#*-}/; s/@FFI_VERSION_NUMBER@/30803/" $S/$FFI/include/ffi.h.in > $O/obj/ffi-inc/ffi.h
    cp $S/$FFI/src/$a/ffitarget.h $O/obj/ffi-inc/
    local f="-DFFI_STATIC_BUILD -DFFI_BUILDING -I$H/src -I$O/obj/ffi-inc -I$S/$FFI/include -I$S/$FFI/src/$a -I$S/$FFI/src" s=$S/$FFI/src/aarch64/sysv.S; [ $a = aarch64 ] || s=src/ffi_arm.S
    cc_all $O/obj/ffi "$B $f" $S/$FFI/src/{prep_cif,types,$a/ffi}.c; cc_all $O/obj/ffi-s "-w $f" $s; rm -f $O/lib/ffi.lib; "$AR4" rcs $O/lib/ffi.lib $O/obj/ffi/*.obj $O/obj/ffi-s/*.obj
}
for port in "${@:-arm32 arm64}"; do for port in $port; do
    nt4arch $port; O=out/$port; A=$O/Python39; rm -rf $A/{include,libs}; mkdir -p $O/obj $O/lib $A/DLLs; armrt $O
    PF="$B -DPY3_DLLNAME=L\"python3\" -I$P/PC -I$P/Include -I$P/Include/internal"
    cc_all $O/obj/compat "-O2 -I$H/../common/xp -w" ../common/xp/{xpcompat,c99}.c; archive $O/lib/compat.lib $O/obj/compat
    cc_all $O/obj/pyxp "$B" src/pyxp.c; archive $O/lib/pyxp.lib $O/obj/pyxp
    cc_all $O/obj/z "$B" $S/$Z/{adler32,compress,crc32,deflate,infback,inffast,inflate,inftrees,trees,uncompr,zutil}.c; archive $O/lib/z.lib $O/obj/z
    cc_all $O/obj/dll "-O2 -w" src/dllmain.c
    DEFS=$O/obj/defs; mkdir -p $DEFS; cp $NT4/imports/xp-${NT4_ARCH#xp-}/*.def $DEFS/
    implib rpcrt4 UuidCreateSequential; implib crypt32 CertOpenStore CertCloseStore CertEnumCertificatesInStore CertEnumCRLsInStore CertGetEnhancedKeyUsage CertFreeCertificateContext CertFreeCRLContext CertAddStoreToCollection CertOpenSystemStoreW CertDuplicateCertificateContext CertFindCertificateInStore CertGetCertificateContextProperty
    SYS="-L$O/lib $O/lib/pyxp.lib $O/lib/compat.lib -lws2_32 -ladvapi32 -luser32 -lshell32 -lversion -lole32"
    # python39.dll, and python3.dll, which hands on to it
    cc_all $O/obj/core "$PF -DPy_BUILD_CORE -DPy_BUILD_CORE_BUILTIN -DPy_ENABLE_SHARED -D_USRDLL -DMS_DLL_ID=\"3.9\" -D_Py_HAVE_ZLIB -DPLATLIBDIR=\"lib\" -I$P/Python -I$S/$Z" $(vcx pythoncore)
    link_exe $A/python39.dll -Xlinker -implib:$O/lib/python39.lib -Xlinker -dll $ARMRT $O/obj/dll/src_dllmain.obj $O/obj/core/*.obj $O/lib/z.lib $SYS
    exports $A/python39.dll python39
    # the libraries of the modules
    mkdir -p $O/obj/ffi-inc; local_lib $port; [ -f $O/lib/ssl.lib ] || SSL=$SSL ./ssl.sh $port
    # the modules
    M="$PF -DPy_BUILD_CORE_MODULE"; L=$O/lib
    pyd _socket; pyd select; pyd unicodedata; pyd _asyncio; pyd _overlapped; pyd _multiprocessing; pyd _queue; pyd _zoneinfo; pyd _uuid -lrpcrt4; pyd winsound -lwinmm
    F="-DMODULE_NAME=\"sqlite3\" -I$S/$SQ" pyd _sqlite3 $L/sqlite3.lib
    F="-I$S/$BZ" pyd _bz2 $L/bz2.lib
    F="-DLZMA_API_STATIC -I$S/$XZ/src/liblzma/api" pyd _lzma $L/lzma.lib
    F="-DPYEXPAT_EXPORTS -DHAVE_EXPAT_H -DXML_STATIC -I$P/Modules/expat" pyd pyexpat
    F="-DUSE_PYEXPAT_CAPI -DXML_STATIC -I$P/Modules/expat" pyd _elementtree
    F="-DCONFIG_$W -DANSI -I$P/Modules/_decimal/libmpdec" pyd _decimal
    F="$NOSEH -DPIXP_OLE -DFFI_BUILDING -DFFI_STATIC_BUILD -I$O/obj/ffi-inc" pyd _ctypes $L/ffi.lib -loleaut32
    F="-I$O/ssl/include" pyd _hashlib $L/crypto.lib -lcrypt32 -lgdi32
    F="-DPIXP_CRYPT -I$O/ssl/include" pyd _ssl $L/ssl.lib $L/crypto.lib -lcrypt32 -lgdi32
    # (for its tests alone: not in the package)
    D=$O/tests; mkdir -p $D; rm -f $A/DLLs/_*test*.pyd
    for m in _testcapi _testinternalcapi _testbuffer _testimportmultiple _testmultiphase; do pyd $m; done; F=-DPIXP_OLE pyd _ctypes_test -loleaut32; D=
    # the programs
    for r in python_exe pythonw_exe python_nt pylauncher; do     # (the resources: version, icon)
        sed 's#icons\\#icons/#' $P/PC/$r.rc > $O/obj/$r.rc
        (cd $P/PC; "$NT4_RC" /nologo /C 1252 /I. /I../Include /I"$(SDK=${PIXP_SDK:-$(sed -n "s/^PIXP_SDK=//p" $NT4/nt4.env)}; echo ${SDK:-$NT4/target/pixp-sdk})/inc" "/DORIGINAL_FILENAME=\"${r%_*}\"" /DFIELD3=25150 /fo $H/$O/obj/$r.res $H/$O/obj/$r.rc > $H/$O/obj/rc.log 2>&1) || { cat $O/obj/rc.log; exit 1; }
    done
    cc_all $O/obj/exe "$PF -DPy_BUILD_CORE -D_CONSOLE" $P/Programs/python.c src/wmain.c; cc_all $O/obj/exew "$PF -DPIXP_WINMAIN" $P/PC/WinMain.c src/wmain.c
    link_exe $A/python.exe $ARMRT $O/obj/exe/*.obj $O/obj/python_exe.res $L/python39.lib $SYS -Xlinker -entry:mainCRTStartup
    link_exe $A/pythonw.exe $ARMRT $O/obj/exew/*.obj $O/obj/pythonw_exe.res $L/python39.lib $SYS; llvm-objcopy-18 --subsystem windows:5.1 $A/pythonw.exe    # (nt4-gcc links for the console)
    mkdir -p $O/venv     # (the python.exe of a virtual environment, which starts the real one)
    (cd $P/PC; "$NT4_RC" /nologo /C 1252 /I. /I../Include /I../../../../$O/obj /I"$(SDK=${PIXP_SDK:-$(sed -n "s/^PIXP_SDK=//p" $NT4/nt4.env)}; echo ${SDK:-$NT4/target/pixp-sdk})/inc" "/DORIGINAL_FILENAME=\"venvlauncher\"" /DFIELD3=25150 /DPY_ICON /fo $H/$O/obj/venv.res $H/$O/obj/pylauncher.rc > $H/$O/obj/rc.log 2>&1) || { cat $O/obj/rc.log; exit 1; }
    cc_all $O/obj/venv "$PF -D_CONSOLE -DVENV_REDIRECT -DLSTATUS=LONG -DMAXINT=INT_MAX" $P/PC/launcher.c src/wmain.c; cc_all $O/obj/venvw "$PF -D_WINDOWS -DVENV_REDIRECT -DLSTATUS=LONG -DMAXINT=INT_MAX -DPIXP_WINMAIN" $P/PC/launcher.c src/wmain.c
    link_exe $O/venv/python.exe $ARMRT $O/obj/venv/*.obj $O/obj/venv.res $SYS -Xlinker -entry:mainCRTStartup
    link_exe $O/venv/pythonw.exe $ARMRT $O/obj/venvw/*.obj $O/obj/venv.res $SYS; llvm-objcopy-18 --subsystem windows:5.1 $O/venv/pythonw.exe    # (nt4-gcc links for the console)
    "$CC4" -O2 -w -c -o $O/obj/py3.obj $P/PC/python3dll.c; link_exe $A/python3.dll -Xlinker -dll -Xlinker -implib:$O/obj/python3.lib -Xlinker -def:$P/PC/python3.def $ARMRT $O/obj/dll/src_dllmain.obj $O/obj/py3.obj $O/lib/python39.lib
    # the library (without Tk's parts, which are not here), the licences and the certificates
    rm -rf $A/Lib; cp -r $P/Lib $A/; rm -rf $A/Lib/{tkinter,idlelib,turtledemo,turtle.py,lib2to3/tests,test,unittest/test,sqlite3/test,ctypes/test,distutils/tests,distutils/command/*.exe,msilib} $A/python3?*.lib
    cp $O/venv/*.exe $A/Lib/venv/scripts/nt/
    mkdir -p $A/Scripts; cp -r $P/Include $A/include; cp $P/PC/pyconfig.h $A/include/; mkdir -p $A/libs; cp $O/lib/python39.lib $O/obj/python3.lib $A/libs/
    cp ../curl/out/dl/cacert.pem $A/cacert.pem 2> /dev/null || curl -fsSL -o $A/cacert.pem https://curl.se/ca/cacert.pem
    for x in "Python:$P/LICENSE" "OpenSSL 3.5:$O/ssl/LICENSE.txt" "xz (liblzma):$S/$XZ/COPYING" "bzip2:$S/$BZ/LICENSE" "libffi:$S/$FFI/LICENSE" "zlib:$S/$Z/LICENSE"; do
        printf '%s\n%s\n\n' "==== ${x%%:*}" "================"; cat "${x#*:}"; echo; done > $A/LICENSE.txt
    echo "SQLite is in the public domain (https://www.sqlite.org/copyright.html)." >> $A/LICENSE.txt
    [ ! -f README.PIXP.md ] || cp README.PIXP.md $A/
done; done
