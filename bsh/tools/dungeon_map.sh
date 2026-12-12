#!/usr/bin/env bash
# Dungeon layouts as an image, to see what the graph generator makes (the game's --dungeon-map,
#   src/dungeons/dbg/map.c)
#   bash bsh/tools/dungeon_map.sh [--seed <n>] [--nobuild] [extra game args]
#   - a sheet of 4 x 4 layouts, seeds <n> to <n> + 15 (666 unless --seed), each zone sized by its seed
#   - writes tst/dungeons/layouts.png (graphics' own png writer, no imagemagick); 2 pixels a block, x right, z down, through
#     each dungeon's floor's first air layer: rock dark, walls grey, rooms sand, the entrance green, corridors brown,
#     stairs blue, shafts red and the zone's edge yellow; exits use a synthetic flat surface
#   - pure: no world is made, the same seed draws the same image (compare a change before and after)
set -uo pipefail
cd "$(dirname "$0")/../.."
seed=666
build=1
args=()
while [[ $# -gt 0 ]]; do
    case "$1" in
        --seed) seed="$2"; shift 2 ;;
        --nobuild) build=0; shift ;;
        *) args+=("$1"); shift ;;
    esac
done
if [[ ${build} == "1" ]]; then
    bash bsh/build.sh zoxel --debug --logs > /dev/null || { echo "!! build failed"; exit 1; }
fi
bin=$(ls -t bin/zoxel_*_dev/zoxel-dev.bin 2>/dev/null | head -1)
if [[ -z "${bin}" ]]; then
    echo "!! no dev binary in bin/zoxel_*_dev"
    exit 1
fi
out="$(pwd)/tst/dungeons"
mkdir -p "${out}"
rm -f "${out}/layouts.png"
(cd "$(dirname "${bin}")" && nice -n 10 timeout 120 "./$(basename "${bin}")" --dungeon-map --dungeon-seed "${seed}" \
    --dungeon-out "${out}" --background --nosaves "${args[@]}" 2>&1 | grep -E "\[dungeon\]|ERROR|WARN")
[[ -s "${out}/layouts.png" ]] || { echo "!! no layouts.png"; exit 1; }
ls "${out}"
