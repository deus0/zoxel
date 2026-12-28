#!/usr/bin/env bash
# Shoots the body's moves, a strip of frames each (walk, run, jump, punch, the sword's draw...), to look at
#   bash bsh/move_views.sh [zox/bsh/tst.sh args]   (--nobuild for the last build)
#   - src/tst/actions/move_views.c: each move's frames, then put side by side in <move>.png
set -uo pipefail
here="$(cd "$(dirname "$0")/.." && pwd)"
make -s -C "${here}" link
cd "${here}/zox"
bash bsh/tst.sh move_views --game zoxel "$@" | grep -a "PASSED\|FAIL\|never started"
dir="${zox_tst_dir:-tst}/actions/move_views"
for first in "${dir}"/*_0.bmp; do
    move="${first%_0.bmp}"
    magick $(ls "${move}"_[0-9].bmp | sort -V) +append "${move}.png" && echo "> ${move}.png"
done
