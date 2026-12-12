#!/usr/bin/env bash
# Drop the player down the nearest dungeon's shaft and capture its view to tst/dungeon/dungeon_view/.
#   bash bsh/tools/view_dungeon.sh [bsh/tst.sh args]   (zox_tst_seed=<n> for one world, --nobuild for the last build)
#   - the player's game: once spawned and settled, into the nearest dungeon with a shaft (gam/zoxel/tst/dungeons)
#   - logs the shaft, the entrance room, where the player landed and its voxels; the layouts alone: dungeon_map.sh
set -euo pipefail
cd "$(dirname "$0")/../.."
export zox_tst_dir="${zox_tst_dir:-tst/dungeon}"
bash bsh/tst.sh dungeon_view "$@"
echo "> Screenshot [${zox_tst_dir}/dungeon_view/dungeon_view.png]"
