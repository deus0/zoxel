#!/usr/bin/env bash
# The maps of 3 x 3 regions round region 0, 0 as images, to see what world generation made (the game's --maps,
#   src/towns/dbg/maps_dump.c): height, biome, vegetation, town, lod, overview; blocks with --chunks
#   bash bsh/tool.sh maps [--seed <n>] [--full] [--chunks] [--regions <n>] [--nobuild] [extra game args]
#   - and what the regions planned (src/towns/dbg/maps_plan.c): plan.bmp over the heights, tables (zones, caves, nodes,
#     highways, along .tsv), the roads summed up and the worst six from the side
#   - the same seed draws the same maps (666 unless --seed)
#   - --full: every tunk at full detail, not coarser far away
#   - --regions <n>: the regions n each way instead (8: 17 x 17, 8704 blocks a side), no tunks: regions_height, _biome,
#     _lod, _plan and regions.tsv, a pixel every 8 blocks; with --full every region at lod 0 (src/towns/dbg/maps_regions.c)
#   - tunks only by default (their maps, no chunks or meshes); --chunks streams chunks too for the top blocks map
#   - writes ${zox_maps_out:-tst/maps}/<map>.bmp, and <map>.png beside each with imagemagick; a pixel a block, x right,
#     z down
#   - a world of its own, no player: a stream point in the middle of region 0, 0, far 68 (a circle reaching the 9
#     regions' corners)
# Many seeds, a small dump each (5 x 5 regions unless --regions), four at once (zox_maps_jobs), into
#   ${zox_maps_out:-tst/maps_seeds}/<seed>/:
#   --seeds <first>-<last>, or <seed>,<seed>..: their maps on one picture, sheet.png, their numbers in a table, sheet.tsv
#   --show <map>,<map>..: the maps it shows, biome,plan unless said
#   --slice <x,z,x,z>: the land from the side along a line of blocks, at full detail with its chunks, into
#     ${zox_maps_out:-tst/maps_slice}/slice.png: ground, water, caves, dungeons, roads, bridges, tunnels
#   --view "<x,z,yaw,above>;..": pictures of the land from places on it, blocks and degrees (0 looks along +z, 90 +x), into
#     ${zox_maps_out:-tst/maps_view}/view_<x>_<z>_<yaw>.png (1080p, little fog, far 8 or --far <n> last)
# Read a dump again, no game run (bsh/tools/maps/):
#   --stats [folder]: the land as numbers: biomes, heights, whether it repeats, towns, roads, what each generation step
#     cost (also at a dump's end)
#   --compare <before> <after>: two dumps, what changed on each map (changed_<map>.png in ${zox_maps_out:-tst/maps_compare})
#     and their numbers side by side
#   --atlas [folder]: a --regions dump as one picture with everything on it, atlas.png: climate, seas, mountains, roads, towns
#   --side <road>: one road of the last dump from the side, by its id in highways.tsv
set -uo pipefail
cd "$(dirname "$0")/../.."
source bsh/devops/host.sh
seed=666
build=1
mode="--maps"
regions=0
seeds=""
slice=""
view=""
show="biome,plan"
args=()
out="$(realpath -m "${zox_maps_out:-tst/maps}")"
tool=bin/maps
if [[ ! -x ${tool} || -n "$(find bsh/tools/maps -newer ${tool})" ]]; then
    mkdir -p bin
    "$(host_cc)" -std=gnu99 -O3 -Wall bsh/tools/maps/_.c -lm -o "${tool}" || exit 1
fi
while [[ $# -gt 0 ]]; do
    case "$1" in
        --seed) seed="$2"; shift 2 ;;
        --slice) slice="$2"; mode="--maps-slice $2"; out="$(realpath -m "${zox_maps_out:-tst/maps_slice}")"; shift 2 ;;
        --view) view="$2"; mode="--maps-view $2"; out="$(realpath -m "${zox_maps_out:-tst/maps_view}")"; shift 2 ;;
        --seeds) seeds="$2"; shift 2 ;;
        --show) show="$2"; shift 2 ;;
        --stats) exec "${tool}" stats "${2:-${out}}" ;;
        --compare)
            out="${zox_maps_out:-tst/maps_compare}"
            mkdir -p "${out}"
            for folder in "$2" "$3"; do
                "${tool}" stats "${folder}" > /dev/null || exit 1
            done
            exec "${tool}" compare "$2" "$3" "${out}" ;;
        --atlas) exec "${tool}" atlas "${2:-${out}}" ;;
        --side) exec "${tool}" roads "${out}" --road "$2" ;;
        --chunks) mode="--maps-chunks"; shift ;;
        --regions) regions="$2"; mode="--maps-regions $2"; shift 2 ;;
        --full) args+=("--maps-full"); shift ;;
        --nobuild) build=0; shift ;;
        *) args+=("$1"); shift ;;
    esac
done
if [[ ${build} == "1" ]]; then
    bash bsh/build.sh zoxel --debug --logs > /dev/null 2>&1 || { echo "!! build failed"; exit 1; }
fi
bin=$(ls -t bin/zoxel_*_dev/zoxel-dev.bin 2>/dev/null | head -1)
if [[ -z "${bin}" ]]; then
    echo "!! no dev binary in bin/zoxel_*_dev"
    exit 1
fi
if [[ -n "${seeds}" ]]; then
    out="${zox_maps_out:-tst/maps_seeds}"
    [[ "${seeds}" =~ ^([0-9]+)-([0-9]+)$ ]] && seeds="$(seq -s, "${BASH_REMATCH[1]}" "${BASH_REMATCH[2]}")"
    IFS=, read -ra list <<< "${seeds}"
    [[ ${regions} == "0" ]] && regions=2
    mkdir -p "${out}"
    began=${EPOCHREALTIME/./}
    printf '%s\n' "${list[@]}" | xargs -P "${zox_maps_jobs:-4}" -I{} env zox_maps_out="${out}/{}" \
        bash bsh/tools/maps.sh --nobuild --regions "${regions}" --seed {} "${args[@]}" > "${out}/seeds.log" 2>&1
    took=$(( (${EPOCHREALTIME/./} - began) / 1000 ))
    "${tool}" sheet "${out}" "${show}" "${list[@]/#/${out}/}" || { echo "!! see ${out}/seeds.log"; exit 1; }
    echo "[${#list[@]}] seeds in [${took}ms], [$(( took / ${#list[@]} ))ms] a seed: ${out}/sheet.png"
    exit 0
fi
far=68
[[ ${regions} != "0" ]] && far=1
[[ -n "${view}" ]] && far=8 && args=(--fog 0.008 --1080p "${args[@]}")
if [[ -n "${slice}" ]]; then
    # stream points along it, 15 at most, chunks of 16 blocks: far enough each that they meet
    IFS=, read -r x z x2 z2 <<< "${slice}"
    far=$(( ((x2 > x ? x2 - x : x - x2) + (z2 > z ? z2 - z : z - z2)) / 240 + 2 ))
fi
mkdir -p "${out}"
# the last dump, by its own names: the folder may hold other things
for name in height biome vegetation town blocks lod overview plan regions_height regions_biome regions_lod regions_plan regions_mountain; do
    rm -f "${out}/${name}.bmp" "${out}/${name}.png"
done
rm -f "${out}"/side_*.png "${out}"/{zones,caves,nodes,highways,along,regions}.tsv
if [[ -z "${WAYLAND_DISPLAY:-}${DISPLAY:-}" ]]; then
    export SDL_VIDEODRIVER="${SDL_VIDEODRIVER:-offscreen}"     # no display: hidden anyway
fi
(cd "$(dirname "${bin}")" && nice -n 10 timeout 900 "./$(basename "${bin}")" ${mode} --maps-seed "${seed}" --maps-out "${out}" \
    --background --nosaves --far "${far}" "${args[@]}" 2>&1 | grep -E "\[maps\]|ERROR|WARN")
[[ -n "${slice}" ]] && exec "${tool}" slice "${out}"
if [[ -n "${view}" ]]; then
    for bmp in "${out}"/view_*.bmp; do
        [[ -f "${bmp}" ]] && magick "${bmp}" "${bmp%.bmp}.png" && rm "${bmp}" && echo "${bmp%.bmp}.png"
    done
    exit 0
fi
if command -v magick > /dev/null; then
    for bmp in "${out}"/*.bmp; do
        [[ -f "${bmp}" ]] && magick "${bmp}" "${bmp%.bmp}.png"
    done
fi
if [[ ${regions} == "0" ]]; then
    "${tool}" roads "${out}" --worst 6
fi
"${tool}" stats "${out}"
ls "${out}"
