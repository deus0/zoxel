#!/usr/bin/env bash
# Shoots the body's moves, a strip of frames each (walk, run, jump, punch, the sword's draw...), to look at
#   bash bsh/tools/move_views.sh [bsh/tst.sh args]   (--nobuild for the last build)
#   - gam/zoxel/tst/actions/move_views.c: each move's frames, then put side by side in <move>.png
set -uo pipefail
cd "$(dirname "$0")/../.."
bash bsh/tst.sh move_views "$@" | grep -a "PASSED\|FAIL\|never started"
dir="${zox_tst_dir:-tst}/actions/move_views"
for first in "${dir}"/*_0.bmp; do
    move="${first%_0.bmp}"
    magick $(ls "${move}"_[0-9].bmp | sort -V) +append "${move}.png" && echo "> ${move}.png"
done
