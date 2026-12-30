#!/bin/bash
# Packs the WordPress plugin: web/site/plugin/build.sh UP_FOLDER OUT.zip   (UP_FOLDER holds the pictures, the ZIPs and seed-play.html)
set -e; here=$(cd "$(dirname "$0")" && pwd); up=$(realpath "$1"); out=$(realpath -m "$2"); t=$(mktemp -d); mkdir -p "$t/seed/files"
python3 "$here/../build.py" "$here/../../../app/build/edmmachine.fwsc" "{{FILES}}" "$t/seed/page.html" https://github.com/ascorbin/seed
cp "$here/seed.php" "$t/seed/"; cp "$up"/seed-screens.webp "$up"/seed-preview.png "$up"/seed-play.html "$up"/seed-v0-{071,083}-{firmware,source}.zip "$t/seed/files/"
rm -f "$out"; (cd "$t" && zip -qr "$out" seed); rm -r "$t"
