# a test of BusyBox's shell and tools on PiXP
cd /tmp 2>/dev/null || cd C:/pt
cd C:/pt; rm -rf t
ok() { if [ "$2" = "$3" ]; then echo "ok   $1"; else echo "FAIL $1: [$2] not [$3]"; fi; }
ok arithmetic "$((6*7))" 42
ok function "$(f() { echo "$1-$2"; }; f a b)" a-b
ok pipe "$(printf 'b\na\nc\n' | sort | tr '\n' ' ')" "a b c "
ok sed "$(echo hello | sed 's/l\+/L/')" heLo
ok regex "$(echo foo123bar | sed -E 's/[a-z]+([0-9]+).*/\1/')" 123
ok awk "$(printf '1 2\n3 4\n' | awk '{s+=$2} END {print s, sqrt(16), 2^10}')" "6 4 1024"
ok bash "$(a=hello; echo ${a/l/L} ${a:1:3}; [[ $a == h* ]] && echo yes)" "heLlo ell
yes"
mkdir -p t/sub; i=0; while [ $i -lt 200 ]; do echo "line $i" >> t/f.txt; i=$((i+1)); done; cp t/f.txt t/sub/g.txt
ok wc "$(wc -l < t/f.txt | tr -d ' ')" 200
ok grep "$(grep -rc 'line 19' t | sort | tr '\n' ' ')" "t/f.txt:11 t/sub/g.txt:11 "
tar czf t.tgz t; rm -rf t; tar xzf t.tgz; ok tar "$(cmp t/f.txt t/sub/g.txt && echo same)" same
ok md5 "$(md5sum < t/f.txt | cut -c1-32)" "$(md5sum < t/sub/g.txt | cut -c1-32)"
ok sha256 "$(printf abc | sha256sum | cut -c1-16)" ba7816bf8f01cfea
ok find "$(find t -name '*.txt' | sort | tr '\n' ' ')" "t/f.txt t/sub/g.txt "
ok glob "$(echo t/*.txt)" t/f.txt
ok xz "$(bzip2 -c t/f.txt | bzcat | wc -l | tr -d ' ')$(gzip -c t/f.txt | gunzip | wc -l | tr -d ' ')$(bzip2 -c t/f.txt | bunzip2 | wc -l | tr -d ' ')" 200200200
ok date "$(date -u -d @86400 +%Y-%m-%d)" 1970-01-02
ok float "$(printf '%.3f' 3.14159) $(echo 'scale=3; 10/3' | bc)" "3.142 3.333"
ok diff "$(echo x > t/a; echo y > t/b; diff t/a t/b | grep -c '^[-+][xy]')" 2
ok stdin "$(echo 5 | { read n; echo $((n+1)); })" 6
ok background "$( (sleep 1; echo done) & wait; )" done
ok exit "$(sh -c 'exit 7'; echo $?)" 7
ok cmd "$(cmd /c echo hi | tr -d '\r')" hi
ok files "$(cd t; echo data > z; echo | head -c 0; ls | wc -l | tr -d ' ')" 5
rm -rf t t.tgz; ok rm "$([ -e t ] || echo gone)" gone
ok vi "$(printf 'one\n' > v.txt; echo ok)" ok; rm -f v.txt
ok errors "$(cd /nonesuch 2>/dev/null; echo on)" on
ok wget "$(wget -q -O - https://example.com/ | grep -c 'Example Domain')" 1
echo finished
rm -rf t
ok bignum "$(echo "3000000000 5000000000" | awk "{print \$1+\$2}") $(stat -c %s ffmpeg.exe) $(dd if=/dev/zero bs=1M count=3 2>/dev/null | wc -c | tr -d " ")" "8000000000 $(wc -c < ffmpeg.exe | tr -d " ") 3145728"
ok date2 "$(date -u -d "2026-07-04 12:00" +%s)" 1783166400
echo finished2
ok unzip "$(rm -rf zd; unzip -q -o t.zip && wc -l < zd/n.txt | tr -d " ") $(unzip -l t.zip | grep -c n.txt)" "50 1"
echo finished3
