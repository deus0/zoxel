#!/usr/bin/env bash
# Pictures of a realm's smashable blocks being broken (the game's --smash-view, src/vodes/dbg/smash_view.c)
#   bash bsh/tool.sh view_smash [--seed <n>] [--out <folder>] [--nobuild]
#   - whole, chips, cracks, the break, falling, lying: <folder>/<n>_<picture>.png (tst/smash, seed 1)
set -uo pipefail
cd "$(dirname "$0")/../.."
seed=1
build=1
out="$(pwd)/tst/smash"
while [[ $# -gt 0 ]]; do
    case "$1" in
        --seed) seed="$2"; shift 2 ;;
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
mkdir -p "${out}"
lavapipe=$(ls /usr/share/vulkan/icd.d/lvp_icd*.json 2>/dev/null | head -1)     # software drawing, no display needed
shots=$(mktemp -d)
(cd "$(dirname "${bin}")" && SDL_VIDEODRIVER=offscreen VK_DRIVER_FILES="${lavapipe}" VK_ICD_FILENAMES="${lavapipe}" \
    zox_tst_seed="${seed}" nice -n 10 timeout 300 stdbuf -oL "./$(basename "${bin}")" --smash-view "${shots}" \
    --autostart --tiny --nohud --nouis --background --nosaves --window 1280x720 2>&1 | grep -E "\[smash\]|ERROR")
for f in "${shots}"/*.bmp; do
    [[ -s "${f}" ]] && magick "${f}" "${out}/${seed}_$(basename "${f}" .bmp).png" && rm "${f}"
done
rmdir "${shots}"
ls "${out}"
