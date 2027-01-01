#!/bin/sh
# build.sh [DIRECTORY]: cputest.com, with the gcc of an x86 Linux (-m16)
cd "$(dirname "$0")" && o=${1:-../out/test} && mkdir -p "$o" &&
gcc -m16 -march=i486 -O1 -ffreestanding -fno-pic -fno-pie -fno-stack-protector -fno-asynchronous-unwind-tables -fcf-protection=none -fno-omit-frame-pointer \
    -nostdlib -static -no-pie -Wl,-m,elf_i386,-Ttext=0x100,--oformat=binary,--build-id=none -o "$o/cputest.com" start.S cputest.c && ls -l "$o/cputest.com"
