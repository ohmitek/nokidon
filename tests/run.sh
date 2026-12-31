#!/usr/bin/env bash
# UI and network tests on a computer: ./run.sh RESULT_DIR
set -uo pipefail
python3 -I "$(dirname "$(readlink -f "$0")")/texts.py" || exit 1
R=$(dirname "$(readlink -f "$0")"); mkdir -p "$1"; T=$(readlink -f "$1"); mkdir -p "$T"/{verkko,ui,qml}
cp "$R"/../app/qml/* "$T/qml/"
sed -i 's/import QtQuick 1.0/import QtQuick 2.0/' "$T"/qml/*.qml
magick -size 1600x1200 plasma: "$T/iso.jpg"; magick -size 60x40 xc:red "$T/a.webp"; magick -size 60x40 xc:'rgba(0,0,255,0.5)' -define webp:lossless=true "$T/b.webp"
curl -sS -m 20 'https://mementomori.social/api/v1/timelines/public?limit=20&only_media=true' > "$T/aikajana.json"
( cd "$T/verkko" && qmake-qt5 "$R/network.pro" >/dev/null && make -j6 >make.log 2>&1 || { grep error make.log; exit 1; }
  timeout 60 ./nettest mementomori.social /api/v2/instance ok mementomori.social - vaara mementomori.social /api/v1/timelines/home luvaton mementomori.social "$T/iso.jpg" kuva mementomori.social '/api/v1/timelines/public?limit=2' linkki mementomori.social /api/v2/instance ok mastodon.online /api/v1/instance ok mastodon.social /api/v1/instance ok ) & a=$!
( cd "$T/ui" && qmake-qt5 "$R/ui/ui.pro" >/dev/null && make -j6 >make.log 2>&1 || { grep error make.log; exit 1; }
  QT_QUICK_BACKEND=software QT_QPA_PLATFORM=offscreen timeout 60 ./uitest "$T/qml" "$T/aikajana.json" "$T" ) & b=$!
wait $a; x=$?; wait $b; y=$?; echo "network=$x ui=$y"; exit $((x | y))
