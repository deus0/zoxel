#!/usr/bin/env bash
# Draws 12 seeds' continents (src/continents/tst/land.c), a pixel block a region: the land, and beside it the uplift,
#   closing orange and parting blue, with its plates and the way each drifts (white land, blue sea). And one world's
#   35 round its middle, joined where they join (continent_world)
set -uo pipefail
cd "$(dirname "$0")/../.."
zox_tst_dir=tst bash bsh/tst.sh continent_sheet "$@"
code=$?
for bmp in tst/continents/continent_sheet/*.bmp; do
    [[ -f "${bmp}" ]] || continue
    magick "${bmp}" "${bmp%.bmp}.png"
    echo "> ${bmp%.bmp}.png"
done
exit "$code"
