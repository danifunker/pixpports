# assemble.sh (sourced by build.sh): out/<port>/Git out of what was built
B=$H/../busybox/out/$port/busybox/busybox.exe; U=$H/../curl/out/$port/curl; D=$O/Git
for f in $B $U/curl.exe $O/putty/plink.exe; do [ -f $f ] || { echo "git: no $f: build that port first"; exit 1; }; done
mkdir -p $D/bin $D/etc $D/libexec/git-core/mergetools $D/share/git-core/templates/{info,hooks} $D/licenses
cp $S/git.exe $U/curl.exe $O/putty/{plink,pscp,pageant,puttygen}.exe $B $D/bin/
# (one file of BusyBox is the shell by its name; the shell has the other commands within it)
cp $B $D/bin/sh.exe; cp $B $D/bin/bash.exe
cp src/folder/ssh $D/bin/; cp src/folder/git-{upload-pack,receive-pack,upload-archive} $D/bin/
cp $S/git-{http-fetch,sh-i18n--envsubst}.exe $S/git-remote-http.exe $D/libexec/git-core/; cp $S/git-remote-http.exe $D/libexec/git-core/git-remote-https.exe
for f in $TEXT; do cp $S/$f $D/libexec/git-core/; done; cp $S/mergetools/[a-z]* $D/libexec/git-core/mergetools/
cp $S/templates/description $D/share/git-core/templates/; cp $S/templates/info/exclude $D/share/git-core/templates/info/
sed 's/$/\r/' src/folder/git-bash.cmd > $D/git-bash.cmd
cp src/folder/etc/{bashrc,gitconfig} $S/contrib/completion/git-prompt.sh $U/curl-ca-bundle.crt $D/etc/; cp $U/curl-ca-bundle.crt $D/bin/
cp $S/COPYING $D/licenses/Git.txt; cp $U/COPYING.txt $D/licenses/curl.txt; cp $H/../busybox/out/$port/busybox/LICENSE.txt $D/licenses/BusyBox.txt; cp $O/putty/LICENCE.txt $D/licenses/PuTTY.txt
[ ! -f README.PIXP.md ] || cp README.PIXP.md $D/
echo "OK   Git ($port): $(du -sk $D | cut -f1) KB"
