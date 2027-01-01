#!/bin/bash
# Compiles our programs into a new version folder of the system at $1 (default /) and makes it the current one:
#   /usr/local/lib/eee -> eee-versions/202612291830
# With EEE_PACK=folder it only fills that folder, for an update package.
set -euo pipefail
cd "$(dirname "$0")"
v=${EEE_VERSION:-$(date -u +%Y%m%d%H%M)}
name=${EEE_NAME:-$(tr -dc 0-9. < VERSION 2>/dev/null || true)}; name=${name:-0.0.0}         # 0.1.0 is for people, the date number decides what is newer
lib=${1:-/}; lib=${lib%/}/usr/local/lib
to=${EEE_PACK:-$lib/eee-versions/$v}
install -d "$to/art"
read -ra sdl <<<"$(sdl2-config --cflags --libs | tr "\n" " ")"
for p in launcher eee-test disegno architetto tastiera meteoriti italia scacchi sistema corpo mondo sudoku tabelline labirinto circuiti cartoni memoria ritmi parole geometria pizzeria fumetti robot canzoni missioni mattoncini animali bandiere cartoni-gif eee-mp3 computer scrivi letture storia diario mercato ripasso; do
    fast=()             # the photos of Architetto count a lot: the newer arithmetic of the Celeron M (SSE2) is four times as fast as the old one
    case $p.$(gcc -dumpmachine) in architetto.i[3-6]86*) fast=(-msse2 -mfpmath=sse -fno-trapping-math);; esac
    gcc -O2 "${fast[@]}" -Wall -o "$to/$p.new" $p.c "${sdl[@]}" -Wl,--as-needed -lSDL2_image -lSDL2_ttf -lqrencode -lX11 -lm
    mv "$to/$p.new" "$to/$p"
done
install -m 644 art/* "$to/art/"
install -m 644 apps.conf sfide.conf mp3-LICENZA.txt "$to/"
install -m 755 eee-usb eee-parents eee-update session admin-console "$to/"
install -d "$to/parents"
install -m 644 parents/index.html parents/icon.png "$to/parents/"
echo "$v" > "$to/version"
echo "$name" > "$to/name"
[ -z "${EEE_PACK:-}" ] || exit 0
if [ -d "$lib/eee" ] && [ ! -L "$lib/eee" ]; then mv "$lib/eee" "$lib/eee-versions/0"; fi      # from before there were versions
ln -sfn "eee-versions/$v" "$lib/eee.new"; mv -T "$lib/eee.new" "$lib/eee"
( cd "$lib/eee-versions" && ls -d [0-9]* | sort -n | head -n -3 | while read -r old; do [ "$old" = "$v" ] || rm -rf -- "./$old"; done )
sync -f "$lib"
