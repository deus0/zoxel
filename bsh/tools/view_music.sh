#!/usr/bin/env bash
# A realm's songs in the music editor: pictures of its piano roll and a summary (the game's --view-music,
#   src/editor/dbg/music_view.c)
#   bash bsh/tool.sh view_music [<seed>] [--out <folder>] [--nobuild]
#   - its overworld's stopped, then playing part way, its towns' zoomed out: <folder>/<seed>_<picture>.png
#     (tst/music, seed 1)
set -uo pipefail
cd "$(dirname "$0")/../.."
seed=1
[[ $# -gt 0 && "$1" != --* ]] && seed="$1" && shift
build=1
out="$(pwd)/tst/music"
while [[ $# -gt 0 ]]; do
    case "$1" in
        --out) out="$(realpath -m "$2")"; shift 2 ;;
        --nobuild) build=0; shift ;;
        *) echo "!! unknown [$1]"; exit 1 ;;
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
if ! grep -q -- "--view-music" "${bin}"; then
    echo "!! the last build is older than --view-music, run without --nobuild"
    exit 1
fi
mkdir -p "${out}"
lavapipe=$(ls /usr/share/vulkan/icd.d/lvp_icd*.json 2>/dev/null | head -1)     # software drawing, no display needed
shots=$(mktemp -d)
(cd "$(dirname "${bin}")" && SDL_VIDEODRIVER=offscreen VK_DRIVER_FILES="${lavapipe}" VK_ICD_FILENAMES="${lavapipe}" \
    nice -n 10 timeout 300 stdbuf -oL "./$(basename "${bin}")" --view-music "${seed}" --view-music-out "${shots}" \
    --background --nosaves --window 1280x720 2>&1 | grep -E "\[music\]|ERROR")
for f in "${shots}"/*.bmp; do
    [[ -s "${f}" ]] && magick "${f}" "${out}/${seed}_$(basename "${f}" .bmp).png" && rm "${f}"
done
rmdir "${shots}"
ls "${out}/${seed}"_*.png
