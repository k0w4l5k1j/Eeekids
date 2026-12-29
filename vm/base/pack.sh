#!/bin/bash
# Makes an update package from this folder: pack.sh OUTPUT-FOLDER ["what is new"]
set -euo pipefail
out=$(realpath -m "$1"); notes=${2:-}; cd "$(dirname "$0")"
v=${EEE_VERSION:-$(date -u +%Y%m%d%H%M)}; f=eeekids-$v.tar.xz
d=$(mktemp -d /var/tmp/eee-pack.XXXX); trap 'rm -rf -- "$d"' EXIT
EEE_VERSION=$v EEE_PACK=$d bash build.sh
install -d "$out"
tar -C "$d" --sort=name --owner=0 --group=0 --numeric-owner -cf - . | xz -6 > "$out/$f"
NOTES=$notes python3 - "$out" "$f" "$v" <<'P'
import hashlib, json, os, sys
out, f, v = sys.argv[1:]
b = open(f'{out}/{f}', 'rb').read()
json.dump(dict(version=int(v), file=f, size=len(b), sha256=hashlib.sha256(b).hexdigest(), notes=os.environ['NOTES']), open(out + '/latest.json', 'w'), indent=1)
P
echo "$v"
