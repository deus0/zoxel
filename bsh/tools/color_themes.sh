#!/usr/bin/env bash
# Draws realms' colour themes as a grid (src/colors/tst/themes.c): a row a seed, a block a harmony
set -uo pipefail
zox_tst_dir=tst bash bsh/tst.sh color_themes "$@"
code=$?
bmp=tst/colorz/color_themes/color_themes.bmp
if [[ -f "${bmp}" ]]; then
    magick "${bmp}" -filter point -resize 200% "${bmp%.bmp}.png"
    echo "> ${bmp%.bmp}.png"
fi
exit "$code"
