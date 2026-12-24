#!/usr/bin/env bash
# A tool's pictures by the game: builds it, runs it with the tool's launch argument and no display, its bmps to pngs
#   source bsh/devops/pictures.sh, from a script in bsh/tools:
#   pictures_begin <folder> "$@"        its options: [<seed>] [--seed <n>] [--out <folder>] [--nobuild]
#   pictures_run <tag> <game args>      the game's log lines by [tag] and its errors; its bmps are written to ${shots}
#   - <folder>/<seed>_<picture>.png, seed 1; the seed is its world's too
#   - its first game argument must be in the build, an older one is refused

pictures_begin() {
    seed=1
    build=1
    out="$(realpath -m "$1")"
    shift
    [[ $# -gt 0 && "$1" != --* ]] && seed="$1" && shift
    while [[ $# -gt 0 ]]; do
        case "$1" in
            --seed) seed="$2"; shift 2 ;;
            --out) out="$(realpath -m "$2")"; shift 2 ;;
            --nobuild) build=0; shift ;;
            *) echo "!! unknown [$1]"; exit 1 ;;
        esac
    done
    shots=$(mktemp -d)
}

pictures_run() {
    local tag="$1" bin lavapipe f
    shift
    if [[ ${build} == "1" ]]; then
        bash bsh/build.sh zoxel --debug --logs > /dev/null || { echo "!! build failed"; exit 1; }
    fi
    bin=$(ls -t bin/zoxel_*_dev/zoxel-dev.bin 2>/dev/null | head -1)
    if [[ -z "${bin}" ]] || ! grep -q -- "$1" "${bin}"; then
        echo "!! no dev build with [$1], run without --nobuild"
        exit 1
    fi
    mkdir -p "${out}"
    lavapipe=$(ls /usr/share/vulkan/icd.d/lvp_icd*.json 2>/dev/null | head -1)     # software drawing, no display needed
    (cd "$(dirname "${bin}")" && SDL_VIDEODRIVER=offscreen VK_DRIVER_FILES="${lavapipe}" VK_ICD_FILENAMES="${lavapipe}" \
        zox_tst_seed="${seed}" nice -n 10 timeout 300 stdbuf -oL "./$(basename "${bin}")" "$@" \
        --background --nosaves --window 1280x720 2>&1 | grep -E "\[${tag}\]|ERROR")
    for f in "${shots}"/*.bmp; do
        [[ -s "${f}" ]] && magick "${f}" "${out}/${seed}_$(basename "${f}" .bmp).png" && rm "${f}"
    done
    rmdir "${shots}"
    ls "${out}/${seed}"_*.png
}
