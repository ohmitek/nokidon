#!/usr/bin/env bash
# Kääntää Symbian-projektin eristetyssä kontissa: ./kaanna.sh KANSIO
# Ei verkkoa, lähdekoodi vain luettavissa. Tulos ja lokit: out/KANSIO/
set -euo pipefail
cd "$(dirname "$(readlink -f "$0")")"
p=${1:?käyttö: ./kaanna.sh KANSIO}; p=${p%/}; o="out/$p"; mkdir -p "$o"; rm -f "$o"/*.sis
IMG=keinedx2/symbian-belle-buildtools@sha256:bdacb10911be4f7f48a01ffc079c768067d137813d321eb91d3e7275164b9b36
id=$(docker create --network none --cap-drop ALL --security-opt no-new-privileges --memory 6g -e TAR_OPTIONS=--no-same-owner \
     -v "$PWD/$p:/src:ro" "$IMG" /src /tmp/tulos)
trap 'docker rm -f "$id" >/dev/null' EXIT
rc=0; docker start -a "$id" || rc=$?
for f in qmake-sbs.log sispack.log; do docker cp -q "$id:/tmp/$f" "$o/" 2>/dev/null || true; done
docker cp -q "$id:/tmp/tulos/." "$o/" 2>/dev/null || true
for f in "$o"/*.log; do python3 -I siivoa_loki.py "$f"; done
ls -l "$o"; exit "$rc"
