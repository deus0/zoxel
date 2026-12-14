#!/usr/bin/env bash
# Captures what the player sees once spawned, to tst/screenshot/<flags>_<time>.png, each run its own file
#   bash bsh/tool.sh screenshot [--bmp] [--xr-sim] [--vulkan] [--nobuild] [game args]
#   - --bmp: a bmp instead of a png; --xr-sim: the XR simulator's two eyes side by side (1440x720)
#   - --menus: the player's game menus opened first, to look at the ui
#   - zox_tst_seed=<n>: the world's seed (the same view to compare); zox_tst_save=<realm folder>: a copy of a real save
#   - runs the screenshot capture through bsh/tst.sh (its build, software rendering unless --gpu or --visible)
set -euo pipefail
cd "$(dirname "$0")/../.."
format=png
label=""
args=()
for arg in "$@"; do
    if [[ "${arg}" == "--bmp" ]]; then
        format=bmp
        continue
    fi
    if [[ "${arg}" == "--menus" ]]; then
        export zox_tst_screenshot_menus=1
        label+="menus_"
        continue
    fi
    args+=("${arg}")
    [[ "${arg}" == --* && "${arg}" != "--nobuild" ]] && label+="${arg#--}_"
done
name="${label}$(date +%Y%m%d_%H%M%S).${format}"
zox_tst_screenshot="${name}" bash bsh/tst.sh screenshot "${args[@]}"
echo "> tst/screenshot/${name}"
