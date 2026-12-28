#!/usr/bin/env bash
# Pictures of zoxel's voxel trees, in a grid a cell a block, each with its size in blocks (the game's --trees,
#   src/trees/dbg/view.c)
#   bash bsh/view_voxel_trees.sh [<tree seeds>] [--seed <n>] [--out <folder>] [--nobuild]
#   - tree seeds: up to 6 ("1,2,3,4"), side by side in trees.png, the first from the front and from a corner,
#     then swaying in the wind: 4 seconds in sway.gif, 8 frames of it side by side in sway.png
#   - --seed: their realm's, its colours
#   - <folder>/<seed>_<picture>.png (out/voxel_trees); its log has each one's voxels, vertices and memory
set -uo pipefail
here="$(cd "$(dirname "$0")/.." && pwd)"
make -s -C "${here}" link
cd "${here}/zox"
source bsh/devops/pictures.sh
pictures_game=zoxel
trees="1,2,3,4"
[[ $# -gt 0 && "$1" != --* ]] && trees="$1" && shift
pictures_begin "${here}/out/voxel_trees" "$@"
pictures_run trees --trees "${seed}:${trees}:${shots}"
if command -v magick > /dev/null; then
    sway=("${out}/${seed}"_sway_[0-9][0-9].png)
    crop=(-gravity center -crop 560x720+0+0 +repage)
    magick -delay 10 -loop 0 "${sway[@]}" "${crop[@]}" -resize 75% -layers optimize "${out}/${seed}_sway.gif"
    strip=()
    for (( i = 0; i < ${#sway[@]}; i += 5 )); do
        strip+=("${sway[i]}")
    done
    magick "${strip[@]}" "${crop[@]}" -resize 50% +append "${out}/${seed}_sway.png"
    rm "${sway[@]}"
    ls "${out}/${seed}"_sway.*
fi
