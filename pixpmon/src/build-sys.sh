# build-sys.sh: run by a64.sh in out/<port>/sys: pixpmon.sys for the port, against the DDK of its kit
set -e
if [ "${A64_CPU:-arm64}" = arm ]; then CPUD=-D_ARM_ MC=arm KL=; else CPUD=-D_ARM64_ MC=arm64 KL="libcntpr.lib a64krt.lib"; fi
D=$KIT/ddk
w() { printf 'Z:%s' "$1" | tr / '\\'; }
export INCLUDE="$(w $D/inc);$(w $D/inc/wdm);$(w $KIT/inc);$(w $KIT/inc/crt);$(w /a64/inc);$(w /tmp/a64msvcinc)"
export LIB="$(w $D/lib)" _LINK_=
export CL="-nologo -O2 -Gy -GF -GS- -Zi -W3 -D_A64_XPDDK_ -D_KERNEL_MODE $CPUD -D_DDK_ -DWIN32 -D_NDEBUG -DNDEBUG -DUNICODE -D_UNICODE -D_WIN32_WINNT=0x0501 -DWINVER=0x0501 -d2FH4- -wd4996 -wd4115 -wd4214 ${A64_CL:-}"
cl -c -Fodriver.obj driver.c
rc -nologo -i"$(w $KIT/inc)" -fo"$(w $PWD/driver.res)" driver.rc
link -nologo -machine:$MC -driver -subsystem:native -osversion:5.01 -entry:DriverEntry -nodefaultlib -release -opt:ref -opt:icf \
    -merge:.CRT=.rdata -map:pixpmon.map -out:pixpmon.sys driver.obj driver.res ntoskrnl.lib hal.lib $KL
perl /a64/pever.pl -$MC pixpmon.sys
