#!/usr/bin/env bash
# Capture Zixel's terrain overview and the player view after GPU restoration.
set -euo pipefail
cd "$(dirname "$0")/../.."

usage() {
    echo "Usage: bash bsh/tools/zixel_capture.sh [seed] [opengl|vulkan] [--nobuild]"
}

if [[ ${1:-} == --help || ${1:-} == -h ]]; then
    usage
    exit 0
fi

seed="${1:-666}"
backend="${2:-opengl}"
if [[ ! $seed =~ ^[0-9]+$ || ( $backend != opengl && $backend != vulkan ) ||
      ( -n ${3:-} && $3 != --nobuild ) || $# -gt 3 ]]; then
    usage >&2
    exit 2
fi

capture_dir="$PWD/out/zixel-previews/$seed/$backend"
args=(--unity)
if [[ $backend == vulkan ]]; then
    args+=(--vulkan)
fi
if [[ ${3:-} == --nobuild ]]; then
    args+=(--nobuild)
fi

SDL_AUDIODRIVER="${SDL_AUDIODRIVER:-dummy}" \
    zox_tst_game=zixel zox_tst_seed="$seed" zox_tst_dir="$capture_dir" \
    zox_tst_out="zixel_capture_$backend" bash bsh/tst.sh zixel_mesh_capture "${args[@]}"

screenshots="$capture_dir/zoxgame/zixel_mesh_capture"
cp "$screenshots/zixel_world.bmp" "$capture_dir/terrain.bmp"
cp "$screenshots/zixel_restored.bmp" "$capture_dir/player-restored.bmp"
printf '%s\n' "$capture_dir/terrain.bmp" "$capture_dir/player-restored.bmp"
