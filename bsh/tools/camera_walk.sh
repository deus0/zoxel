#!/usr/bin/env bash
# Goes over the camera as a player walks about at random (tst camera_walk): a table a seed, of what each move did to
#   the view, and every frame of the walk saved to look into
#   bash bsh/tools/camera_walk.sh                  seeds 1 2 3
#   bash bsh/tools/camera_walk.sh 7 8 --nobuild    those seeds (and any bsh/tst.sh arguments, i.e. --vulkan --unity)
#   - sway: a first person view's turn off its body's heading and its look; snap: the view's most turn in a frame; height: the
#     eyes over the body; jolt: their most move against the body in a frame
#   - the frames: tst/camera_walk/<seed>.csv
set -uo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/../.."
seeds=()
while [[ ${1:-} =~ ^[0-9]+$ ]]; do
    seeds+=("$1")
    shift
done
[[ ${#seeds[@]} == 0 ]] && seeds=(1 2 3)
dir="${zox_tst_dir:-tst}"
mkdir -p "${dir}/camera_walk"
code=0
for seed in "${seeds[@]}"; do
    output=$(zox_tst_seed="${seed}" bash bsh/tst.sh camera_walk "$@" 2>&1) || code=1
    echo "seed ${seed}"
    echo "${output}" | grep -a "camera_walk: \|PASSED\|FAIL\|build failed" | grep -av "^ *|" | sed 's/.*\[tst\]//'
    csv=$(find "${dir}" -name walk.csv -path "*camera_walk*" | head -1)
    [[ -n "${csv}" ]] && mv "${csv}" "${dir}/camera_walk/${seed}.csv"
    [[ " $* " == *" --nobuild "* ]] || set -- "$@" --nobuild
done
exit ${code}
