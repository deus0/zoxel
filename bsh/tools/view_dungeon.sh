#!/usr/bin/env bash
# Capture the view up a dungeon's stairs, or drop down its shaft, under tst/dungeon/dungeon_view/.
#   bash bsh/tools/view_dungeon.sh [bsh/tst.sh args]   (zox_tst_seed=<n> for one world, --nobuild for the last build)
#   - prefers the nearest dungeon with stairs, then the nearest with a shaft (gam/zoxel/world/tst/dungeons)
#   - logs the exit, the entrance room, the player's position and its voxels; see dungeon_map.sh for layouts.
set -euo pipefail
cd "$(dirname "$0")/../.."
export zox_tst_dir="${zox_tst_dir:-tst/dungeon}"
export zox_tst_seed="${zox_tst_seed:-579667459}"
bash bsh/tst.sh dungeon_view --nohud "$@"
echo "> Screenshot [${zox_tst_dir}/dungeon_view/dungeon_view.png]"
