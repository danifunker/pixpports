#!/usr/bin/env bash
# publish.sh APP VERSION: a GitHub release with the files of ../release for APP, from the commit that is pushed. PUBLIC.
set -euo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/.."; APP=$1 VER=$2 TAG=$1-$2 REPO=danifunker/pixpports
case $APP in npp) D=notepadpp ;; *) D=$APP ;; esac
[ "$(git rev-parse HEAD)" = "$(git ls-remote origin refs/heads/main | cut -f1)" ] || { echo "push main first" >&2; exit 1; }
T=$(mktemp -d); cp release/$TAG-pixpsp1-* "$T/"; ( cd "$T"; sha256sum * > SHA256SUMS.txt )
{ tail -n +3 $D/README.PIXP.md | sed "s#](\.\./#](https://github.com/$REPO/blob/$TAG/#g; s#](pictures/#](https://raw.githubusercontent.com/$REPO/$TAG/$D/pictures/#g"; printf '\n## Licences\n\nEach download has them in `licenses`. The source is in `%s-pixpsp1-src.zip`.\n' "$TAG"; } > "$T.md"
gh release create "$TAG" -R $REPO --target "$(git rev-parse HEAD)" --title "$(head -1 $D/README.PIXP.md | sed 's/^# //') ($VER)" --notes-file "$T.md" "$T"/*
