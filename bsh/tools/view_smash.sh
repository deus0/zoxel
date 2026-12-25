#!/usr/bin/env bash
# Pictures of a realm's smashable blocks being broken (the game's --smash-view, src/vodes/dbg/smash_view.c)
#   bash bsh/tool.sh view_smash [--seed <n>] [--out <folder>] [--nobuild]
#   - whole, chips, cracks, the break, falling, lying: <folder>/<n>_<picture>.png (out/smash, seed 1)
set -uo pipefail
cd "$(dirname "$0")/../.."
source bsh/devops/pictures.sh
pictures_begin out/smash "$@"
pictures_run smash --smash-view "${shots}" --autostart --tiny --nohud --nouis
