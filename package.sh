#!/bin/sh
# package.sh -- build both artifacts and lay out the SD-card folder.
#
# The game data (gameloft/games/bia2, ~1.3 GB) is NOT copied by default: it
# belongs to the player. Set BIA2_PACKAGE_DATA=1 to include it.
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
cd "$HERE"

rm -f bia2_nx.nsp launcher/romfs/bia2_nx.nsp launcher/romfs/bia2_nx.build launcher/bia2_nx.nro
./build.sh
./launcher/build.sh

VERSION=1.0.0
OUT="dist/bia2_nx_sd_v$VERSION"
rm -rf "$OUT"
mkdir -p "$OUT"

cp launcher/bia2_nx.nro "$OUT/bia2_nx.nro"
cp dist/README.txt "$OUT/README.txt"

if [ "${BIA2_PACKAGE_DATA:-0}" = 1 ]; then
  mkdir -p "$OUT/gameloft/games"
  if [ -d gameloft/games/BIA2 ]; then
    cp -a gameloft/games/BIA2 "$OUT/gameloft/games/bia2"
  elif [ -d gameloft/games/bia2 ]; then
    cp -a gameloft/games/bia2 "$OUT/gameloft/games/bia2"
  fi
fi

if command -v zip >/dev/null 2>&1; then
  (cd dist && rm -f "bia2_nx_sd_v$VERSION.zip" && zip -qr "bia2_nx_sd_v$VERSION.zip" "bia2_nx_sd_v$VERSION")
else
  python3 tools/zipdir.py "$OUT" "dist/bia2_nx_sd_v$VERSION.zip"
fi
echo "dist/bia2_nx_sd_v$VERSION.zip"


