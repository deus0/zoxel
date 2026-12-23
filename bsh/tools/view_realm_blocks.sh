#!/usr/bin/env bash
# A realm's blocks from many realms, each from a corner, to compare their shapes and colours by eye (the game's --blocks,
#   src/debug/dbg/realm_blocks.c)
#   bash bsh/tool.sh view_realm_blocks [<names>] [--realms <n>] [--out <folder>] [--nobuild] [extra game args]
#   - names: a list ("grass,dirt,sand,stone,wood,leaves,road" unless said; a second of a name by its ID, block_dirt_2),
#     all (every block the realm has, up to two of a name) or items (its items that aren't blocks)
#   - --realms <n>: realms of seeds 1 to n (4)
#   - writes realm_<seed>.png, 7 a row, into --out (tst/realm_blocks); realms.png, all of them, when each is one row
set -uo pipefail
cd "$(dirname "$0")/../.."
names="grass,dirt,sand,stone,wood,leaves,road"
[[ $# -gt 0 && "$1" != --* ]] && names="$1" && shift
realms=4
build=1
out="tst/realm_blocks"
args=()
while [[ $# -gt 0 ]]; do
    case "$1" in
        --realms) realms="$2"; shift 2 ;;
        --out) out="$2"; shift 2 ;;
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
if ! grep -q -- "--blocks-realms" "${bin}"; then
    echo "!! the last build is older than --blocks, run without --nobuild"
    exit 1
fi
out="$(realpath -m "${out}")"
mkdir -p "${out}"
rm -f "${out}"/realm_*.bmp "${out}"/realm_*.png "${out}/realms.png"
if [[ -z "${WAYLAND_DISPLAY:-}${DISPLAY:-}" ]]; then
    export SDL_VIDEODRIVER="${SDL_VIDEODRIVER:-offscreen}"     # no display: hidden anyway
fi
(cd "$(dirname "${bin}")" && nice -n 10 timeout 900 "./$(basename "${bin}")" --blocks "${names}" --blocks-realms "${realms}" \
    --blocks-out "${out}" --window 1750x250 --background --nosaves "${args[@]}" 2>&1 | grep -E "\[blocks\]|ERROR|WARN")
rows=0
for first in "${out}"/realm_*_00.bmp; do
    [[ -f "${first}" ]] || { echo "!! no pictures"; exit 1; }
    pages=("${first%_00.bmp}"_*.bmp)
    magick "${pages[@]}" -append "${first%_00.bmp}.png" && rm "${pages[@]}"
    rows=$(( ${#pages[@]} > rows ? ${#pages[@]} : rows ))
done
[[ ${rows} == "1" ]] && magick "${out}"/realm_*.png -append "${out}/realms.png"
ls "${out}"/*.png
