#!/usr/bin/env bash
# Profiles the game: every frame's time and systems, by phase (loading, playing), the slowest systems and spikes
#   bash bsh/tool.sh profile                       a new game, 90 seconds
#   bash bsh/tool.sh profile --continue <dir>      a save slot (a saves folder, i.e. one pulled off the Quest)
#   bash bsh/tool.sh profile --bin bin/perf_vk/perf_vk.bin --tst perf_terrain --stress --far 8    a test, profiled
#     (a build with the tests: doc/stats/metrics.md's perf_vk), seeded 666
#   options: --release (what players run: debug's cpu costs are several times release's), --build (rebuild first),
#     --seconds <n>, --window <WxH> (1280x720), --soft (lavapipe: no gpu needed, render systems far slower),
#     --bin <path> (another build: an older commit's, to compare; one before the state log is all one phase),
#     --save (the report into doc/stats/profile.md, its exact command above it: the current profile, one file,
#     git diff between commits shows which systems and modules moved),
#     --cold (the gpu driver's shader cache emptied first: a first launch, its pipelines compiled ~0.5s; else kept
#     warm in tst/profile/cache, as a player's second launch, so runs compare),
#     --ids (the components added and removed most each phase: two observers on every add and remove, they slow
#     merges 0.5 to 0.8ms a busy frame, so off by default),
#     anything else goes to the game (i.e. --far 16)
#   the normal Vulkan builds (bash bsh/build.sh zoxel --debug --logs, or --release --logs), built if missing;
#     offscreen on the gpu, no display needed (a sandboxed shell hides /dev/dri: run it outside)
#   prints a report, its log in tst/profile/profile.log (doc/howto/profiling.md)
set -euo pipefail
cd "$(dirname "$0")/../.."
root="$(pwd)"
command="bash bsh/tool.sh profile $*"
profile_ms=100 cold=0 save_doc=0 seconds=90 window="1280x720" save="" soft=0 mode="--debug" build=0 other_bin="" tst="" game_args=()
while [[ $# -gt 0 ]]; do
    case "$1" in
        --seconds) seconds="$2"; shift 2 ;;
        --window) window="$2"; shift 2 ;;
        --continue) save="$2"; shift 2 ;;
        --soft) soft=1; shift ;;
        --cold) cold=1; shift ;;
        --save) save_doc=1; shift ;;
        --release) mode="--release"; shift ;;
        --build) build=1; shift ;;
        --bin) other_bin="$(realpath "$2")"; shift 2 ;;
        --tst) tst="$2"; shift 2 ;;
        --profile-ms) profile_ms="$2"; shift 2 ;;
        --ids) game_args+=("--profile-ids"); shift ;;
        *) game_args+=("$1"); shift ;;
    esac
done
bin="bin/zoxel_linux_x64_vulkan_sdl_dev/zoxel-dev.bin"
[[ ${mode} == "--release" ]] && bin="bin/zoxel_linux_x64_vulkan_sdl/zoxel.bin"
if [[ -n "${other_bin}" ]]; then
    bin="${other_bin}"
elif [[ ${build} == 1 || ! -f "${bin}" ]]; then
    bash bsh/build.sh zoxel ${mode} --logs > /dev/null 2>&1 \
        || { echo "!! build failed: bash bsh/build.sh zoxel ${mode} --logs" >&2; exit 1; }
fi
render_env=()
if [[ ${soft} == 1 ]]; then
    lavapipe=$(ls /usr/share/vulkan/icd.d/lvp_icd*.json 2> /dev/null | head -1)
    render_env=(VK_DRIVER_FILES="${lavapipe}" VK_ICD_FILENAMES="${lavapipe}")
fi
dir="${root}/tst/profile"
rm -rf "${dir}/home"
[[ ${cold} == 1 ]] && rm -rf "${dir}/cache"
mkdir -p "${dir}/cache"
mkdir -p "${dir}/home/.local/share/zoxel"
start=(--autostart)
if [[ -n "${save}" ]]; then
    cp -r "${save}"/* "${dir}/home/.local/share/zoxel/"
    start=(--continue)
fi
[[ -n "${tst}" ]] && start=(--tst "${tst}")
log="${dir}/profile.log"
# line buffered: a timed out game is killed, its buffered logs would be lost
( cd "$(dirname "${bin}")" && env HOME="${dir}/home" XDG_DATA_HOME="${dir}/home/.local/share" XDG_CACHE_HOME="${dir}/cache" \
    SDL_VIDEODRIVER=offscreen \
    zox_tst_seed=666 "${render_env[@]}" timeout -s INT -k 10 "${seconds}" stdbuf -oL -eL "./$(basename "${bin}")" --mute \
    --window "${window}" --profile --profile-ms "${profile_ms}" "${start[@]}" "${game_args[@]}" > "${log}" 2>&1 ) || true
grep -a -m1 'vulkan device' "${log}" | sed 's/.*+ //' || true
# the game reports each phase as it ends (src/_/tst/profile.c zox_profile_set_phase), then the slowest frames
grep -a '\[profile\] report \[' "${log}" | sed 's/^.*\[profile\] report //'
echo "slowest frames:"
grep -aoP '\[profile\] frame \[[0-9]+\] took \[\K[0-9.]+ms\].*' "${log}" | sort -rn | head -8 \
    | sed -E 's/\].*systems \[[0-9.]+ms\]:/:/; s/^/  /'
echo "log: ${log}"
if [[ ${save_doc} == 1 ]]; then
    doc="${root}/doc/stats/profile.md"
    {
        echo "# Profile"
        echo "The current profile (bash bsh/tool.sh profile --save replaces it): git diff between commits shows what moved."
        echo "How to read it: doc/howto/profiling.md."
        echo
        echo "    ${command}"
        echo
        echo "$(date +%F), commit $(git rev-parse --short HEAD)$(git diff --quiet HEAD -- src gam || echo " and changes"), $(grep -a -m1 'vulkan device' "${log}" | sed 's/.*+ //'), load$(uptime | sed 's/.*load average//')"
        echo
        echo '```'
        grep -a '\[profile\] report \[' "${log}" | sed 's/^.*\[profile\] report //'
        echo '```'
    } > "${doc}"
    echo "saved: ${doc}"
fi
