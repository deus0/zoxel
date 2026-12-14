#!/usr/bin/env bash
# Each block kind's vox drawn by the game at depths 4, 5 and 6 from 4 angles, labelled, to tst/debug/block_views/
#   bash bsh/tool.sh view_blocks [bsh/tst.sh args]   (zox_tst_block=<kind> for one, i.e. dirt; --nobuild for the last build)
#   - src/debug/tol/block_views.c; the kinds are tst block_vox_graphs'
#   - blocks.png: every kind's screenshot in one sheet
set -euo pipefail
cd "$(dirname "$0")/../.."
export zox_tst_dir="${zox_tst_dir:-tst}"
export zox_tst_timeout="${zox_tst_timeout:-3600}"    # every kind, 3 seeds each: ~15 minutes (tst.sh kills at 200s)
bash bsh/tst.sh block_views "$@"
dir="${zox_tst_dir}/debug/block_views"
for f in "${dir}"/*.bmp; do magick "$f" "${f%.bmp}.png" && rm "$f"; done    # the kinds run, others kept
rm -f "${dir}/blocks.png"
magick montage "${dir}"/*.png -tile 3x -geometry 800x600+4+4 -depth 8 -background '#202020' "${dir}/blocks.png"
echo "> Screenshots [${dir}/<kind>.png], all [${dir}/blocks.png]"
