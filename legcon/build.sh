#!/usr/bin/env bash
# build.sh [arm32] [arm64]: legcon (github.com/danifunker/legcon), its Win32 program and the command lc, for the ports of
# PiXPSP1, with the Rust for Windows XP of ruststdwinnt4 (RUSTSTDWINNT4, default ../../ruststdwinnt4).
# LEGCON=DIR builds that checkout as it is, without the patch. Output: out/<port>/legcon/
set -euo pipefail
H="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; cd "$H"; . ../common/nt4cc.sh
COMMIT=477c502
S=${LEGCON:-$H/out/src}
if [ -z "${LEGCON:-}" ] && [ ! -f $S/.ready ]; then
    rm -rf $S; git clone -q https://github.com/danifunker/legcon.git $S; git -C $S checkout -q $COMMIT
    for p in patches/*.diff; do git -C $S apply "$H/$p"; done; touch $S/.ready
fi
mkdir -p out/bin; ln -sf "$(command -v llvm-mt llvm-mt-18 || echo /usr/lib/llvm-18/bin/llvm-mt)" out/bin/mt.exe; export PATH=$H/out/bin:$PATH
RUSTUP_TOOLCHAIN=1.90.0 cargo fetch -q --manifest-path $S/frontends/win32/Cargo.toml
mapfile -t CFG < <(python3 crates.py out/crates)
for port in "${@:-arm32 arm64}"; do for port in $port; do
    nt4arch $port; O=$H/out/$port; mkdir -p $O/lib $O/legcon
    "$CC4" -c -O2 -w -o $O/lib/xpimp.obj src/xpimp.c; "$AR4" cr $O/lib/bcrypt.lib $O/lib/xpimp.obj
    case $port in arm32) T=thumbv7a-xp-windows-msvc A=arm ;; arm64) T=aarch64-xp-windows-msvc A=arm64 ;; esac
    # (uxtheme.dll is in XP, but not in the list of the tool's own check: checked here, with it)
    for d in frontends/win32 .; do
        ( cd $S/$d; CARGO_TARGET_DIR=$O/target NT4_NO_IMPORT_CHECK=1 NT4_TARGET=$T NT4_RUSTFLAGS="-L native=$O/lib -C link-arg=$O/lib/xpimp.obj --remap-path-prefix=$S=legcon --remap-path-prefix=$H/out= --remap-path-prefix=$NT4=nt4 --remap-path-prefix=$HOME=" "$NT4/tools/cargo-nt4" build --release "${CFG[@]}" ) > $O/cargo.log 2>&1 || { grep -vE '^ +Compiling' $O/cargo.log | cut -c1-400 | tail -${ERRS:-40}; exit 1; }
    done
    mkdir -p $O/defs; cp $NT4/imports/xp-$A/* $O/defs/; printf 'LIBRARY uxtheme.dll\nEXPORTS\n    SetWindowTheme\n' > $O/defs/uxtheme.def
    cp $H/README.PIXP.md $O/legcon/; cp $S/LICENSE $O/legcon/COPYING.txt 2> /dev/null || cp $NT4CC/agpl-3.0.txt $O/legcon/COPYING.txt    # (legcon is AGPL-3.0, its repository has no copy of it)
    for e in legcon lc; do
        cp $O/target/$T/release/$e.exe $O/legcon/
        python3 "$NT4/tools/peinfo.py" $O/legcon/$e.exe --defs $O/defs --system "Windows XP SP1" --max-version 5.1 > $O/$e.pe || { grep ERROR $O/$e.pe; exit 1; }
        echo "OK   $(stat -c %s $O/legcon/$e.exe) bytes, out/$port/legcon/$e.exe"
    done
done; done
