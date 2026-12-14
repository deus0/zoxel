#!/usr/bin/env bash
# A realm's items (not blocks) from many realm seeds, each from a 45 degree corner, to compare their models by eye
#   bash bsh/tool.sh view_realm_items [bsh/tst.sh args]   (zox_tst_realms=<n> realms, 10; --nobuild for the last build)
#   - src/debug/tol/realm_blocks.c (zox_tst_items=1); items.png: a row a realm seed
set -euo pipefail
cd "$(dirname "$0")/../.."
export zox_tst_dir="${zox_tst_dir:-tst}"
export zox_tst_timeout="${zox_tst_timeout:-1800}"
export zox_tst_items=1
bash bsh/tst.sh realm_blocks "$@"
dir="${zox_tst_dir}/debug/realm_blocks"
for f in "${dir}"/*.bmp; do magick "$f" "${f%.bmp}.png" && rm "$f"; done
rm -f "${dir}/items.png"
magick "${dir}"/realm_*.png -append "${dir}/items.png"
echo "> Screenshots [${dir}/realm_<seed>.png], all [${dir}/items.png]"
