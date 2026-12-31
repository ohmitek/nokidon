#!/usr/bin/env bash
# Käyttöliittymätestit ja verkkotestit tietokoneella: ./aja.sh TULOSKANSIO
set -uo pipefail
R=$(dirname "$(readlink -f "$0")"); mkdir -p "$1"; T=$(readlink -f "$1"); mkdir -p "$T"/{verkko,ui,qml}
cp "$R"/../sovellus/qml/* "$T/qml/"
sed -i 's/import QtQuick 1.0/import QtQuick 2.0/' "$T"/qml/*.qml
magick -size 1600x1200 plasma: "$T/iso.jpg"; magick -size 60x40 xc:red "$T/a.webp"; magick -size 60x40 xc:'rgba(0,0,255,0.5)' -define webp:lossless=true "$T/b.webp"
curl -sS -m 20 'https://mementomori.social/api/v1/timelines/public?limit=20&only_media=true' > "$T/aikajana.json"
( cd "$T/verkko" && qmake-qt5 "$R/konetesti.pro" >/dev/null && make -j6 >make.log 2>&1 || { grep error make.log; exit 1; }
  timeout 60 ./konetesti mementomori.social /api/v2/instance ok mementomori.social - vaara mementomori.social /api/v1/timelines/home luvaton mementomori.social "$T/iso.jpg" kuva mementomori.social '/api/v1/timelines/public?limit=2' linkki mementomori.social /api/v2/instance ok ) & a=$!
( cd "$T/ui" && qmake-qt5 "$R/ui/ui.pro" >/dev/null && make -j6 >make.log 2>&1 || { grep error make.log; exit 1; }
  QT_QUICK_BACKEND=software QT_QPA_PLATFORM=offscreen timeout 60 ./uitesti "$T/qml" "$T/aikajana.json" "$T" ) & b=$!
wait $a; x=$?; wait $b; y=$?; echo "verkko=$x ui=$y"; exit $((x | y))
