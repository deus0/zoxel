#!/usr/bin/env bash
# The camera walk, a manual test (tst camera_walk, camera_walk_third, camera_walk_hitch): the same moves in first person, third, and with lag spikes, a table of
#   what each move did to the view, and every frame of it saved to look into
#   bash bsh/tests/camera_walk.sh                  at 60 frames a second
#   bash bsh/tests/camera_walk.sh 60 240 --nobuild at each of those (and any bsh/tst.sh arguments, i.e. --vulkan --unity)
#   - sway: a first person view's turn off its body's heading and its look; snap: the view's most turn in a frame; height: the
#     eyes over the body; jolt: their most move against the body in a frame
#   - the frames: tst/camera_walk/<fps>.csv, <fps>_third.csv, <fps>_hitch.csv
set -uo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/../.."
rates=()
while [[ ${1:-} =~ ^[0-9]+$ ]]; do
    rates+=("$1")
    shift
done
[[ ${#rates[@]} == 0 ]] && rates=(60)
dir="${zox_tst_dir:-tst}"
mkdir -p "${dir}/camera_walk"
code=0
for fps in "${rates[@]}"; do
    for view in "" _third _hitch; do
        output=$(zox_tst_fps="${fps}" bash bsh/tst.sh "camera_walk${view}" "$@" 2>&1) || code=1
        echo "${fps} frames a second${view/_/, }"
        echo "${output}" | grep -a "camera_walk: \|PASSED\|FAIL\|build failed" | grep -av "^ *|" | sed 's/.*\[tst\]//'
        csv=$(find "${dir}" -name walk.csv -path "*camera_walk${view}/*" | head -1)
        [[ -n "${csv}" ]] && mv "${csv}" "${dir}/camera_walk/${fps}${view}.csv"
        [[ " $* " == *" --nobuild "* ]] || set -- "$@" --nobuild
    done
done
exit ${code}
