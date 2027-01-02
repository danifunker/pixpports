# mkdisk.sh arm32|arm64 IMAGE: a FAT32 disk with Python, and its tests, to try in a guest
set -e; A=out/$1/Python39 L=out/src/Python-3.9.25/Lib; T=$(mktemp -d -p "$(dirname $2)"); cp -r $A $T/Python39; for d in test unittest/test sqlite3/test ctypes/test distutils/tests lib2to3/tests; do cp -r $L/$d $T/Python39/Lib/$d; done
cp out/$1/tests/*.pyd $T/Python39/DLLs/; cp "${EXTRA_FILE:-README.PIXP.md}" $T/
rm -f $2; truncate -s 900M $2; echo '2048,,c' | sfdisk -q $2; mformat -F -i $2@@1M -v PYTHON ::; (cd $T; mcopy -s -Q -i $2@@1M * ::/); rm -rf "$T"; mdir -i $2@@1M ::/ | tail -2
