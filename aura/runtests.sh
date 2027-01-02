# runtests.sh: in the guest, by busybox sh, from $D/au: every test of run.txt with its exit code and time, to res.txt (part $1 of $2, drive $3)
D=$3; cd $D/au; export TMPDIR=$D/au/tmp$1 TMP=$D/au/tmp$1 TEMP=$D/au/tmp$1; mkdir -p tmp$1 log; i=0; : > res$1.txt
while IFS='|' read -r n c; do i=$((i+1)); [ $((i % $2)) = $1 ] || continue
    a=$(date +%s); timeout ${LIMIT:-900} sh -c "$c" > log/$n.txt 2>&1 < /dev/null; r=$?; echo "$n $r $(($(date +%s)-a))" >> res$1.txt
done < run.txt; echo done >> res$1.txt
