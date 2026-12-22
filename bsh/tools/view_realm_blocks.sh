#!/usr/bin/env bash
# A realm's blocks from many realm seeds, each from a 45 degree corner (3 sides), to compare their colours by eye
#   bash bsh/tool.sh view_realm_blocks [bsh/tst.sh args]   (zox_tst_realms=<n> realms, 10; --nobuild for the last build)
#   - src/debug/tol/realm_blocks.c; realms.png: a row a realm seed
#   - zox_tst_blocks="crate,snow": the blocks named (up to 7) in place of the ground's
#   - zox_tst_blocks=all: every kind of block it has, up to two of a name, a picture each 7
set -euo pipefail
cd "$(dirname "$0")/../.."
export zox_tst_dir="${zox_tst_dir:-tst}"
export zox_tst_timeout="${zox_tst_timeout:-1800}"
bash bsh/tst.sh realm_blocks "$@"
dir="${zox_tst_dir}/debug/realm_blocks"
for f in "${dir}"/*.bmp; do magick "$f" "${f%.bmp}.png" && rm "$f"; done
rm -f "${dir}/realms.png"
magick "${dir}"/realm_*.png -append "${dir}/realms.png"
echo "> Screenshots [${dir}/realm_<seed>.png], all [${dir}/realms.png]"
