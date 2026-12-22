#!/usr/bin/env bash
# The maps of 3 x 3 regions round region 0, 0 as images, to see what world generation made (the game's --maps,
#   src/towns/dbg/maps_dump.c): height, biome, vegetation, town, lod, overview; blocks with --chunks
#   bash bsh/tool.sh maps [--seed <n>] [--full] [--chunks] [--regions <n>] [--nobuild] [--side <road>] [extra game args]
#   - and what the regions planned (src/towns/dbg/maps_plan.c): plan.bmp over the heights, tables (zones, caves, nodes,
#     highways, along .tsv), the roads summed up and the worst six from the side (bsh/tools/maps_plan.c)
#   - --side <road>: one road of the last dump from the side, by its id in highways.tsv, no game run
#   - the same seed draws the same maps (666 unless --seed)
#   - --full: every tunk at full detail, not coarser far away
#   - --regions <n>: the regions n each way instead (8: 17 x 17, 8704 blocks a side), no tunks: regions_height, _biome,
#     _lod, _plan and regions.tsv, a pixel every 8 blocks; with --full every region at lod 0 (src/towns/dbg/maps_regions.c)
#   - tunks only by default (their maps, no chunks or meshes); --chunks streams chunks too for the top blocks map
#   - writes ${zox_maps_out:-tst/maps}/<map>.bmp, and <map>.png beside each with imagemagick; a pixel a block, x right,
#     z down
#   - a world of its own, no player: a stream point in the middle of region 0, 0, far 68 (a circle reaching the 9
#     regions' corners)
set -uo pipefail
cd "$(dirname "$0")/../.."
seed=666
build=1
mode="--maps"
side=""
regions=0
args=()
while [[ $# -gt 0 ]]; do
    case "$1" in
        --seed) seed="$2"; shift 2 ;;
        --side) side="$2"; shift 2 ;;
        --chunks) mode="--maps-chunks"; shift ;;
        --regions) regions="$2"; mode="--maps-regions $2"; shift 2 ;;
        --full) args+=("--maps-full"); shift ;;
        --nobuild) build=0; shift ;;
        *) args+=("$1"); shift ;;
    esac
done
out="$(realpath -m "${zox_maps_out:-tst/maps}")"
tool=bin/maps_plan
if [[ ! -x ${tool} || bsh/tools/maps_plan.c -nt ${tool} ]]; then
    mkdir -p bin
    cc -std=gnu99 -O2 -Wall bsh/tools/maps_plan.c -o "${tool}" || exit 1
fi
if [[ -n "${side}" ]]; then
    exec "${tool}" "${out}" --road "${side}"
fi
if [[ ${build} == "1" ]]; then
    bash bsh/build.sh zoxel --debug --logs > /dev/null 2>&1 || { echo "!! build failed"; exit 1; }
fi
bin=$(ls -t bin/zoxel_*_dev/zoxel-dev.bin 2>/dev/null | head -1)
if [[ -z "${bin}" ]]; then
    echo "!! no dev binary in bin/zoxel_*_dev"
    exit 1
fi
far=68
[[ ${regions} != "0" ]] && far=1
mkdir -p "${out}"
# the last dump, by its own names: the folder may hold other things
for name in height biome vegetation town blocks lod overview plan regions_height regions_biome regions_lod regions_plan; do
    rm -f "${out}/${name}.bmp" "${out}/${name}.png"
done
rm -f "${out}"/side_*.png "${out}"/{zones,caves,nodes,highways,along,regions}.tsv
if [[ -z "${WAYLAND_DISPLAY:-}${DISPLAY:-}" ]]; then
    export SDL_VIDEODRIVER="${SDL_VIDEODRIVER:-offscreen}"     # no display: hidden anyway
fi
(cd "$(dirname "${bin}")" && nice -n 10 timeout 900 "./$(basename "${bin}")" ${mode} --maps-seed "${seed}" --maps-out "${out}" \
    --background --nosaves --far "${far}" "${args[@]}" 2>&1 | grep -E "\[maps\]|ERROR|WARN")
if command -v magick > /dev/null; then
    for bmp in "${out}"/*.bmp; do
        [[ -f "${bmp}" ]] && magick "${bmp}" "${bmp%.bmp}.png"
    done
fi
if [[ ${regions} == "0" ]]; then
    "${tool}" "${out}" --worst 6
fi
ls "${out}"
