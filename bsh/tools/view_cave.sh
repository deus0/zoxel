#!/usr/bin/env bash
# Capture the nearest cave mouth from outside and its tunnel from inside, under tst/cave/caves/cave_view/.
#   bash bsh/tools/view_cave.sh [bsh/tst.sh args]   (zox_tst_seed=<n> for one world, --nobuild for the last build)
set -euo pipefail
cd "$(dirname "$0")/../.."
export zox_tst_dir="${zox_tst_dir:-tst/cave}"
bash bsh/tst.sh cave_view --nohud --far 4 "$@"
echo "> Screenshots [${zox_tst_dir}/caves/cave_view/cave_mouth.png] and [cave_tunnel.png]"
