#!/usr/bin/env bash
# Open a chest on the lit test level and capture it shut, half open, open and with its windows to tst/chest/chest_view/.
#   bash bsh/tools/view_chest.sh [bsh/tst.sh args]   (--nobuild for the last build)
#   - a chest placed in front of the player (gam/zoxel/tst/vodes/chest_view.c): its lid, its "Chest" window
set -euo pipefail
cd "$(dirname "$0")/../.."
export zox_tst_dir="${zox_tst_dir:-tst/chest}"
bash bsh/tst.sh chest_view "$@"
echo "> Screenshots [${zox_tst_dir}/chest_view/chest_shut.png chest_swing.png chest_lid.png chest_open.png]"
