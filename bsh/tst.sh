#!/usr/bin/env bash
# Runs automated tests headless, exit code 0 = all passed
#   bash bsh/tst.sh all [--nobuild] [extra game args]     (make tests; parallel across nproc workers by default)
#   zox_tst_jobs=<n> overrides the worker count; --shard i/n runs only that shard
#   as many runs at once as the machine has room for, whatever the worktree, others wait (bsh/tests/slot.sh)
#   bash bsh/tst.sh <name> [--nobuild] [extra game args]  (make test name=<name>)
#   bash bsh/tst.sh help   (which command for what)
#   bash bsh/tst.sh list
#   bash bsh/tst.sh <list|all> --xr-suite   (native XR simulator checks; its game flows are game tests, bsh/game_tests/run.sh)
#   bash bsh/tst.sh <list|all> --vulkan-suite   (the tests marked zox_tst_set_vulkan, on the vulkan build: gpu_restore,
#     gpu_restore_game; opengl's suite runs them too, so both backends are tested)
#   bash bsh/tst.sh <list|all> --engine-suite, --game-suite   (all's two halves: the engine's tests, src/, and the game's own,
#     gam/<game>/, so CI builds the other games without waiting for zoxel's)
#   bash bsh/tst.sh <list|all> --module <game>/<module>   (a game's sub module's, in the game: --module zoxel/blocks)
#   bash bsh/tst.sh <name|list|all> --module <module>   (all tests owned by that isolated module)
#     a module-owned test (one its module's suite runs, as CI does) runs by name in its module build by default,
#     --unity runs it in the full (unified) app instead
#   bash bsh/tst.sh code_stats [--save]   (src's size per module: bsh/stats/code.sh)
#   --repeat <n>: runs the test(s) n times, for intermittent bugs (i.e. player_spawn --repeat 5)
#   --gdb: runs under gdb, prints a backtrace on crash
#   --visible: shows the window (no --background) on the real gpu, i.e. to compare gpu memory
#   --gpu: hidden, but on the real gpu: in the desktop session, or offscreen without a display (--vulkan only)
#   default is software rendering (mesa llvmpipe, sdl offscreen, no wayland window), since
#     mali faults in a test run once crashed gnome-shell and logged the user out (2026-11-11)
#     still opengl es 3.0 (--gles), the same render path the game takes on mali
#   --stress: full terrain stream distance, tests default to --tiny terrain
#   perf tests (perf_tests below, zox_tst_set_perf) run alone at far 8 (their measuring scale), never in a full run
#   bash bsh/tst.sh stress: every stress test (zox_tst_set_stress: a big load checked), each alone at far 10 unless a
#     size is passed; never in a full run, nor in CI
#     (all): timings are flaky on shared servers, bsh/tests/perf.sh runs them
#   --release: an optimised build with the tests in it (tst/bin/tst_release), for performance numbers (perf_fly,
#     vox_instances_stress): debug builds are -O0, their cpu times are many times a player's
#   --readme: publish aesthetic captures to doc/screenshot/ or doc/gifs/
#   --record: a video of the test to look at, out/tests/<name>_<time>.mp4, the last 10 kept (bsh/tests/record.sh); a test
#     that draws nothing says so
#   --keepsaves: saves to the real save folder, tests default to --nosaves (a /tmp folder, deleted after)
#   --vulkan: the vulkan build (tst/bin/tst_vulkan), on lavapipe (mesa's software vulkan) unless --gpu
#   all --shard <i>/<n>: runs the i'th of n even parts (CI's runners), split by the times in doc/stats/tests.md: the
#     slowest first, each to the part with the least time so far; a test not in it counts 5s
#   all --skip <name>: leaves a test out, more than once for more (CI: --skip lint_builds, its builds do that)
#   all writes each test's result to tst/results.tsv (zox_tst_results=<file> elsewhere): name, seconds, PASSED/FAILED,
#     and why a failure failed (its timeout or stall, else its first error, else how it was killed)
# Tests are added with zox_tst_add in a module's tst folder (see src/_/tst/_.c)
# Safety: low priority, memory capped and killed on timeout, so a bad run can't freeze the pc
#   override with zox_tst_timeout=<seconds> zox_tst_memory=<size> zox_tst_log_max=<bytes>
#   zox_tst_game=<game> builds and tests that game of gam/ (default zoxel), i.e. zox_tst_game=zedit
#   also killed if the machine's MemAvailable drops below zox_tst_mem_floor (KB, default 1GB of the 8GB board),
#   since gpu driver memory isn't under the cgroup cap; trace in tst/<folder>/<name>/<name>.mem
# Fail fast: killed once its log passes zox_tst_log_max (log spam), and the game itself
#   fails a test after 100 logged errors (--tst-errors <n>)
set -uo pipefail
case "${1:-}" in
    help|-h|--help) exec bash "$(dirname "${BASH_SOURCE[0]}")/tests/help.sh" ;;
esac

# --record: its videos need ffmpeg, asked for now, once, not after the test
if [[ -z ${zox_tst_slot:-} && " $* " == *" --record "* && ! ${1:-all} =~ ^(all|list|stress|lint_.*)$ ]]; then
    source "$(dirname "${BASH_SOURCE[0]}")/shared/install_lib.sh"
    if ! zox_require_command ffmpeg "to make a recording an mp4" ffmpeg ffmpeg ffmpeg-free ffmpeg Gyan.FFmpeg ffmpeg; then
        echo "> no ffmpeg, the recording stays a gif"
        export zox_tst_record_fps="${zox_tst_record_fps:-30}"   # players show a gif of 60 slowly
    fi
fi

# a few test runs at once on a machine, across worktrees (bsh/tests/slot.sh); the whole suite and speed tests alone
if [[ -z ${zox_tst_slot:-} && ${1:-list} != list ]]; then
    slot=(bash "$(dirname "${BASH_SOURCE[0]}")/tests/slot.sh")
    [[ $1 == perf_* || $1 == stress || ( $1 == all && " $* " != *" --module "* ) ]] && slot+=(--alone)
    exec "${slot[@]}" bash "${BASH_SOURCE[0]}" "$@"
fi

module_name=""
xr_suite=0
vulkan_suite=0
half=""    # engine or game: only that half of the suite
game_folder=""
game_module=""    # a sub module of the game (gam/<game>/<module>/): only its tests of the game half
test_args=()
while (( $# )); do
    if [[ $1 == --module && ${2-} == */* ]]; then
        if [[ ! $2 =~ ^[a-z_0-9]+/[a-z_0-9]+$ || ! -f gam/$2/_.c ]]; then
            echo "Expected --module <game>/<its module>" >&2
            exit 2
        fi
        export zox_tst_game=${2%/*}
        game_module=$(sed -nE 's/^ *zox_module\(([a-z_0-9]+)\);.*/\1/p' "gam/$2/_.c")
        half=game
        game_folder=$2
        shift 2
    elif [[ $1 == --module ]]; then
        module_name=${2-}
        [[ $module_name == octrees ]] && module_name=collections
        if [[ ! $module_name =~ ^[a-zA-Z_][a-zA-Z_0-9]*$ || ! -f src/$module_name/_.c ]]; then
            echo "Expected --module <source module name>" >&2
            exit 2
        fi
        shift 2
    elif [[ $1 == --xr-suite ]]; then
        xr_suite=1
        shift
    elif [[ $1 == --vulkan-suite ]]; then
        vulkan_suite=1
        test_args+=(--vulkan)
        shift
    elif [[ $1 == --engine-suite || $1 == --game-suite ]]; then
        half=${1#--}
        half=${half%-suite}
        shift
    else
        test_args+=("$1")
        shift
    fi
done
set -- "${test_args[@]}"
name="${1:-all}"
shift || true
if (( xr_suite )) && [[ -n $module_name || ( $name != all && $name != list ) ]]; then
    echo "Expected list or all with --xr-suite, without --module" >&2
    exit 2
fi
if (( vulkan_suite )) && [[ -n $module_name || $xr_suite == 1 || ( $name != all && $name != list ) ]]; then
    echo "Expected list or all with --vulkan-suite, without --module or --xr-suite" >&2
    exit 2
fi
if [[ -n $half && ( -n $module_name || $xr_suite == 1 || ( $name != all && $name != list ) ) ]]; then
    echo "Expected list or all with --${half}-suite, without --module or --xr-suite" >&2
    exit 2
fi
# code_stats: src's size per module, no game run (bsh/stats/code.sh)
if [[ "${name}" == "code_stats" ]]; then
    exec bash bsh/stats/code.sh "$@"
fi
# Opted-in modules may build a rendered binary for discovered app tests; the rest always stay headless.
verified_modules=(dialogues sounds apps rendering textures geometry chunks meshing particles lights models ui editor terrains huds portals skills pals)
module_rendered_optin=0
[[ -n $module_name && " ${verified_modules[*]} " == *" $module_name "* ]] && module_rendered_optin=1
module_has_app_tests=0
if (( module_rendered_optin )) && grep -qP '^\s*zox_tst_(ui_)?set_app\(' "src/$module_name" --include='*.c' -r; then
    module_has_app_tests=1
fi
module_apps=""
if [[ $name == module_builds && -n $module_name ]]; then
    echo headless
    if (( module_has_app_tests )); then echo rendered; fi
    exit 0
fi
build=1
gdb=0
debugged=0         # this run under gdb (--gdb, not the registry's list run)
stress=0
keepsaves=0
visible=0
gpu=0
release=0
repeat=1
readme=0
record=0
vulkan=0
unity=0
shard=""
skips=()
args=()
user_size=0
next_is_repeat=0
next_is_shard=0
next_is_skip=0
for arg in "$@"; do
    if [[ ${next_is_repeat} == "1" ]]; then
        repeat="${arg}"
        next_is_repeat=0
    elif [[ ${next_is_shard} == "1" ]]; then
        shard="${arg}"
        next_is_shard=0
    elif [[ ${next_is_skip} == "1" ]]; then
        skips+=("${arg}")
        next_is_skip=0
    elif [[ "${arg}" == "--repeat" ]]; then
        next_is_repeat=1
    elif [[ "${arg}" == "--shard" ]]; then
        next_is_shard=1
    elif [[ "${arg}" == "--skip" ]]; then
        next_is_skip=1
    elif [[ "${arg}" == "--nobuild" ]]; then
        build=0
    elif [[ "${arg}" == "--readme" ]]; then
        readme=1
    elif [[ "${arg}" == "--record" ]]; then
        record=1
    elif [[ "${arg}" == "--gdb" ]]; then
        gdb=1
    elif [[ "${arg}" == "--stress" ]]; then
        stress=1
    elif [[ "${arg}" == "--visible" ]]; then
        visible=1
        gpu=1
    elif [[ "${arg}" == "--gpu" ]]; then
        gpu=1
    elif [[ "${arg}" == "--release" ]]; then
        release=1
    elif [[ "${arg}" == "--keepsaves" ]]; then
        keepsaves=1
    elif [[ "${arg}" == "--vulkan" ]]; then
        vulkan=1
    elif [[ "${arg}" == "--unity" ]]; then
        unity=1
    else
        args+=("${arg}")
        # a size of terrain asked for: it wins over a perf test's own scale
        [[ "${arg}" == "--tiny" || "${arg}" == "--medium" || "${arg}" == "--large" || "${arg}" == "--far" ]] && user_size=1
    fi
done

if [[ ${record} == "1" && ( ${name} == all || ${name} == list || ${name} == stress || ${name} == lint_* ) ]]; then
    echo "!! --record is for a test by its name" >&2
    exit 2
fi

if [[ "${name}" == "all" && -z $shard ]]; then
    suite_args=()
    if [[ -n $module_name ]]; then
        suite_args=(--module "${module_name}")
        export zox_tst_out="${zox_tst_out:-tst_module_$module_name}"
    elif (( xr_suite )); then
        suite_args=(--xr-suite)
    elif (( vulkan_suite )); then
        suite_args=(--vulkan-suite)
        export zox_tst_out="${zox_tst_out:-tst_vulkan}"
    fi
    if [[ -n $game_module ]]; then
        suite_args+=(--module "$game_folder")
    elif [[ -n $half ]]; then
        suite_args+=("--${half}-suite")
    fi
    exec bash bsh/tests/all.sh "$@" "${suite_args[@]}"
fi

# runs a test (or a lint), how long it took last time first; passed, its time's kept in doc/stats/tests.md, not CI's (its
#   report writes the whole doc) nor one slowed or sped by how it's run (recorded too)
run_timed() {
    local run="$1" tst="$2" began="${EPOCHREALTIME}" code=0 last
    last=$(bash "${root}/bsh/tests/times.sh" "${tst}")
    [[ -n ${last} ]] && echo "> takes about ${last%% *}s (${last#* })"
    "${run}" "${tst}" || code=$?
    if [[ ${code} == "0" && -z ${CI:-} && ${gdb}${stress}${release}${record} == "0000" ]]; then
        bash "${root}/bsh/tests/times.sh" "${tst}" "$(awk -v a="${began}" -v b="${EPOCHREALTIME}" 'BEGIN { printf "%.2f", b - a }')"
    fi
    return ${code}
}

# windows host (git bash): no mesa or egl to render in software, so tests run hidden on the real gpu (--gpu), and
#   the game is an .exe; no systemd or pgrep there, so the memory cap and its guards are off
bin_ext="bin"
windows=0
case "$(uname -s)" in
    MINGW*|MSYS*|CYGWIN*) windows=1; gpu=1; bin_ext="exe" ;;
esac
# no display (a remote shell, the screen off): the real gpu offscreen on vulkan, opengl hangs at its egl device
if [[ ${gpu} == "1" && ${windows} == "0" && -z ${WAYLAND_DISPLAY:-}${DISPLAY:-}${SDL_VIDEODRIVER:-} && ${name} != "list" ]]; then
    if [[ ${visible} == "1" ]]; then
        echo "!! --visible needs a display, there is none here" >&2
        exit 2
    elif [[ ${vulkan} == "0" ]]; then
        echo "!! opengl on the real gpu needs a display, there is none here: add --vulkan, or leave --gpu out" >&2
        exit 2
    fi
    echo "> no display, the gpu offscreen"
    export SDL_VIDEODRIVER=offscreen
fi
# is a game's pid running: windows games have windows pids, which kill -0 (git bash's own) doesn't see
pid_alive() {
    if [[ ${windows} == "1" ]]; then
        tasklist //FI "PID eq ${1}" //NH 2> /dev/null | grep -q " ${1} "
    else
        kill -0 "${1}" 2> /dev/null
    fi
}
timeout_seconds="${zox_tst_timeout:-100}"
memory_max="${zox_tst_memory:-4G}"   # 8GB boards, often idle while tests run
log_max="${zox_tst_log_max:-20000000}"  # 20MB, a healthy test logs a few KB
# system wide guard: gpu driver memory (mali) isn't charged to the cgroup cap, so also
# kill the run when the whole machine's MemAvailable drops below this (in KB)
mem_floor_kb="${zox_tst_mem_floor:-1000000}"
# small terrain unless stress testing it or a size is passed (--far 10 ran at --tiny's far 3), streaming is the
#  heaviest part of a run
if [[ ${stress} == "0" && ${user_size} == "0" ]]; then
    args+=("--tiny")
fi
# saves go to /tmp/zoxel_nosaves_<pid> (on windows %TEMP%, the same folder), so test runs don't fill the real save folder
if [[ ${keepsaves} == "0" ]]; then
    args+=("--nosaves")
fi
mode_args=(--background)
[[ ${visible} == "1" ]] && mode_args=()
# software rendering: no mali context and no compositor involved, so a driver fault can't
# take the desktop down. glvnd libs ahead of the mali folder in ld.so.conf, mesa as vendor
# the egl device for mesa software: 2 on the arm board (0,1 are the drm cards, mesa segfaults on them), 0 on x86
# (with mesa the only vendor it is the one device sdl sees; 2 there fails "Invalid EGL device is requested")
soft_env=()
arm=0
arm_libs=""
[[ "$(uname -m)" == aarch64 ]] && arm=1 && arm_libs=/usr/lib/aarch64-linux-gnu
if [[ ${gpu} == "0" ]]; then
    soft_env=(env
        SDL_VIDEODRIVER=offscreen
        SDL_HINT_EGL_DEVICE="${zox_tst_egl_device:-$(( arm ? 2 : 0 ))}"
        LD_LIBRARY_PATH="${arm_libs}"
        __EGL_VENDOR_LIBRARY_FILENAMES=/usr/share/glvnd/egl_vendor.d/50_mesa.json
        LIBGL_ALWAYS_SOFTWARE=1
        GALLIUM_DRIVER=llvmpipe
        EGL_PLATFORM=surfaceless)
    # vulkan: lavapipe, mesa's software vulkan (vulkan-swrast)
    if [[ ${vulkan} == "1" ]]; then
        lavapipe=$(ls /usr/share/vulkan/icd.d/lvp_icd*.json 2> /dev/null | head -1)
        soft_env+=(VK_DRIVER_FILES="${lavapipe}" VK_ICD_FILENAMES="${lavapipe}")
    fi
    # llvmpipe streams terrain ~2x slower than mali (stream_npcs spawn 52s vs 20s)
    mode_args+=(--gles --tst-timescale 2)
    [[ -z "${zox_tst_timeout:-}" ]] && timeout_seconds=200
fi
root="$(pwd)"
# tst/: logs, and the files tests write to look at (screenshots, wavs), gitignored
#   the game finds it from zox_tst_dir (src/_/tst/_.c zox_tst_path); set, i.e. zox_tst_dir=tst/mine, logs go there
#   and the build to tst/bin/tst_mine/
log_dir="${zox_tst_dir:-${root}/tst}"
[[ "${log_dir}" != /* ]] && log_dir="${root}/${log_dir}"
# with zox_tst_dir set the build goes to tst/bin/tst_<dir>/, zox_tst_out names it
out_name="${zox_tst_out:-}"
[[ -z "${out_name}" && -n "${zox_tst_dir:-}" ]] && out_name="tst_$(basename "${log_dir}")"
# the vulkan build has its own folder, so it's never taken for the opengl one
[[ ${vulkan} == "1" && -z "${out_name}" ]] && out_name="tst_vulkan"
build_target=("${zox_tst_game:-zoxel}")
if [[ -n $module_name ]]; then
    build_target=(--module "$module_name")
    # beside the full app's build, not over it (zox_tst_dir=tst/mine: tst/bin/tst_mine_module_<module>)
    [[ -z ${zox_tst_out:-} ]] && out_name="${out_name:-tst}_module_$module_name"
fi
out_args=()
[[ -n "${out_name}" ]] && out_args=(--out "tst/bin/${out_name}")
[[ ${vulkan} == "1" ]] && out_args+=(--vulkan) || out_args+=(--opengl)
mkdir -p "${log_dir}"
export zox_tst_dir="${log_dir}"
# lint_* tests are scripts (bsh/lint/<name>.sh), not the game: conventions (lint_systems), pure base libraries (lint_base), the maps tool (lint_maps), raw flecs and globals (lint_style), builds (lint_builds), relinks (lint_links)
lints=(lint_systems lint_base lint_maps lint_style lint_links lint_builds)
run_lint() {
    local script="${root}/bsh/lint/${1#lint_}.sh"
    bash "${script}" > "${log_dir}/${1}.log" 2>&1
    local code=$?
    grep -a "\[tst\] \[${1}\]" "${log_dir}/${1}.log" | sed 's/^/    /'
    [[ ${code} != 0 ]] && head -20 "${log_dir}/${1}.log" | grep -v "\[tst\]" | sed 's/^/    | /'
    return ${code}
}

if [[ -n $module_name ]] || (( xr_suite || vulkan_suite )); then lints=(); fi
if [[ -z $module_name && "${name}" == lint_* ]]; then
    run_timed run_lint "${name}"
    exit $?
fi

mkdir -p "${log_dir}"

# the release build with tests, its own folder for vulkan
release_name="tst_release"
release_args=(--opengl)
[[ ${vulkan} == "1" ]] && release_name="tst_release_vulkan" && release_args=(--vulkan)
[[ -n $module_name ]] && release_name="${out_name}_release"
render_bin=""
if [[ -n $module_name && $module_has_app_tests == 1 ]]; then
    render_target="${out_name}_opengl"
    (( vulkan )) && render_target="${out_name}_vulkan"
    (( release )) && render_target+=_release
    render_bin="tst/bin/$render_target/$render_target.$bin_ext"
fi
if [[ -n $module_name ]]; then
    out_args=(--out "tst/bin/$out_name" --headless)
    release_args=(--headless)
fi
if [[ ${build} == "1" && ${release} == "1" ]]; then
    echo "> building release, with the tests"
    if ! (ulimit -v 4500000; zox_extra_dflags="-Dzox_tests" nice -n 19 bash bsh/build.sh "${build_target[@]}" --release --logs \
        --out "tst/bin/${release_name}" "${release_args[@]}" > "${log_dir}/build.log" 2>&1); then
        grep -m 20 "error" "${log_dir}/build.log"
        echo "!! build failed, see [${log_dir#${root}/}/build.log]"
        exit 2
    fi
elif [[ ${build} == "1" ]]; then
    echo "> building debug"
    # cap the compiler too, it's a single big translation unit
    if ! (ulimit -v 4500000; nice -n 19 bash bsh/build.sh "${build_target[@]}" --debug --logs "${out_args[@]}" > "${log_dir}/build.log" 2>&1); then
        grep -m 20 "error" "${log_dir}/build.log"
        echo "!! build failed, see [${log_dir#${root}/}/build.log]"
        exit 2
    fi
fi

# the tested game's dev build (zox_tst_game, build.sh names its folder and binary after it): zoxel's was run for
#   every game
tst_game="${zox_tst_game:-zoxel}"
bin=$(ls -t bin/${tst_game}_*_opengl_*_dev/${tst_game}-dev.${bin_ext} 2>/dev/null | head -1)
[[ -n "${out_name}" ]] && bin="tst/bin/${out_name}/${out_name}.${bin_ext}" && [[ ! -f "${bin}" ]] && bin=""
[[ ${release} == "1" ]] && bin="tst/bin/${release_name}/${release_name}.${bin_ext}"
if [[ ! -f "${bin}" ]]; then
    echo "!! no dev binary found in [bin/${tst_game}_*_dev]"
    exit 2
fi
bin_dir="$(dirname "${bin}")"
bin_name="$(basename "${bin}")"

cap=()
if command -v systemd-run > /dev/null && systemd-run --user --scope -q true 2> /dev/null; then
    cap=(systemd-run --user --scope -q -p "MemoryMax=${memory_max}" -p MemorySwapMax=0)
fi

# runs the game with --tst <name>, output to <log>, returns its exit code
# tests that need more terrain than --tiny (i.e. far lods to compare), the later --medium wins
medium_tests=(camera_walk camera_walk_third camera_walk_hitch lod_chunk_lights lod_swap stream_seams_world chunk_mesh_flicker landfill_refine)
# tests that need the game's far lods (far chunks generated coarse, grown finer as the stream comes: lights cleared)
far_tests=(lod_light_flash_world)
# performance tests: alone they run at far 8 (their measuring scale: not --tiny, whose numbers aren't the game's, the
#   far lods are most of the terrain; far 16 is too slow for a debug build's step limits, pass it with --release), kept
#   out of a full run (all, list_tsts); a size passed (--far 16) wins
perf_tests=(perf_terrain perf_stream perf_stream_edge perf_fly perf_stream_game tables_stream perf_idle perf_place perf_rotate)
# tests that screenshot the world, the hud hidden
nohud_tests=(sky_clouds sky_day head_camera town_view held_item held_block held_view eat_swing)
# README captures share framing settings and a seed. The town panorama needs far, tall terrain.
aesthetic_tests=(aesthetic_town aesthetic_particles)
# shot tools touring the world (view_home: a dozen shots, each settling its streamed terrain): little fog, no hud, and
#   time past the software default (200s killed it before its last shot)
tour_tests=(view_home)
# tests that need the same world every run (picture comparisons, movement and the two-process network pair);
# seed 666, zox_tst_seed overrides it
# two processes: each runs with its <name>_client beside it (a second game, its own log), both must pass; they meet on
#   a net port of their own (--net-port), not a game hosting on the machine
paired_tests=(network_pair)
# app-restart tests pass only when their second process also passes; its marker/file survives between the two
restart_tests=(settings_restart)
net_port="${zox_tst_net_port:-23460}"
seeded_tests=(gpu_restore_game move_feel move_feel_10fps move_feel_turn tables_stream network_pair network_pair_client vode_overlap coop_block_crack npc_attacks player_spawn quest_dialogue perf_place perf_stream_game)
run_game() {
    local tst="$1"
    local log="$2"
    if [[ " $module_apps " == *" $tst "* ]]; then
        local bin_dir=${render_bin%/*} bin_name=${render_bin##*/}
    fi
    local debugger=()
    local test_args=()
    # drawn in software a frame costs its pixels: 1280x720 was a third of a whole game test's time (2026-12-24). A size of
    #  the test's own (zox_tst_set_args) or passed comes after it and wins, a tool's pictures (bsh/tool.sh) keep the full one
    [[ ${gpu} == "0" && -z ${zox_tst_tool:-} && " ${args[*]} " != *" --window "* ]] && test_args+=(--window 320x180)
    # a size passed (--far, --large, --tiny) wins: --medium after it set lod far 6 over a --far 16
    [[ " ${medium_tests[*]} " == *" ${tst} "* && " ${args[*]} " != *" --far "* && " ${args[*]} " != *" --large "* ]] &&
        test_args+=(--medium)
    [[ " ${far_tests[*]} " == *" ${tst} "* && " ${args[*]} " != *" --far "* ]] && test_args+=(--far 16)
    local perf_scale=0
    [[ " ${perf_tests[*]} " == *" ${tst} "* && "${name}" != "all" && ${user_size} == "0" ]] && perf_scale=1
    [[ ${perf_scale} == "1" ]] && test_args+=(--far 8)
    [[ "${name}" == "stress" && ${user_size} == "0" ]] && test_args+=(--far 10) && perf_scale=1
    [[ " ${nohud_tests[*]} " == *" ${tst} "* ]] && test_args+=(--nohud)
    # the test's own args (zox_tst_set_args: "[tst] args: <name> <args>" in its list), e.g. --window 64x64
    local own_args
    own_args=$(cat "${log_dir}/list.log" "${log_dir}/list_render.log" 2>/dev/null | grep -m 1 -aoP "\[tst\] args: ${tst} \K.*")
    [[ -n ${own_args} ]] && read -r -a own_args_array <<< "${own_args}" && test_args+=("${own_args_array[@]}")
    [[ " ${paired_tests[*]} " == *" ${tst%_client} "* ]] && test_args+=(--net-port "${net_port}")
    test_args+=("${sweep_args[@]}")
    local seconds="${timeout_seconds}"
    # far lods load and stream a while: room for them
    [[ " ${far_tests[*]} " == *" ${tst} "* || ${perf_scale} == "1" ]] && seconds=$(( timeout_seconds > 600 ? timeout_seconds : 600 ))
    # medium terrain streams a while too, ~10x slower in software (ci: stream_seams reached step 6 of 10 by 200s): past
    #   a test's own timeout (240s, 480s scaled), so the game's says why before this kills it
    [[ " ${medium_tests[*]} " == *" ${tst} "* ]] && seconds=$(( timeout_seconds > 500 ? timeout_seconds : 500 ))
    local seed_env=()
    [[ " ${seeded_tests[*]} " == *" ${tst} "* ]] && seed_env=(env "zox_tst_seed=${zox_tst_seed:-666}")
    if [[ " ${aesthetic_tests[*]} " == *" ${tst} "* ]]; then
        test_args+=(--fog 0.025 --nohud --nouis --tst-timescale 3)
        seed_env=(env "zox_tst_seed=${zox_tst_seed:-375758414}")
        seconds=$(( timeout_seconds > 300 ? timeout_seconds : 300 ))
        # the readme's framing run alone (or --readme); in a full run a smoke run, as perf tests: far 16 at 1080p
        #   took llvmpipe over 5 minutes to spawn, past this kill, a loaded machine more
        if [[ "${name}" != "all" || ${readme} == "1" ]]; then
            test_args+=(--1080p)
            if [[ "${tst}" == "aesthetic_town" ]]; then
                test_args+=(--far 16 --vertical 8)
                seconds=750     # past its own timeout (240s, timescale 3): its stall check says why first
            fi
        fi
    fi
    if [[ " ${tour_tests[*]} " == *" ${tst} "* ]]; then
        test_args+=(--fog 0.025 --nohud --nouis)
        seconds=$(( timeout_seconds > 600 ? timeout_seconds : 600 ))
    fi
    if [[ ${record} == "1" && ${tst} != list* ]]; then
        rm -f "${log%.log}_recording.gif"
        test_args+=(--tst-record "${log%.log}_recording.gif")
        seconds=$(( timeout_seconds * 5 ))  # its frames take time, as the test's own timeout (src/_/tst/_.c)
    fi
    # the test alone: the registry's list run under gdb exited 1 (gdb's code), --gdb never reached the test; global,
    #  the result's check reads it
    debugged=0
    [[ ${gdb} == "1" && ${tst} != list* ]] && debugged=1
    if [[ ${debugged} == "1" ]]; then
        debugger=(gdb -q -batch -ex "handle SIGPIPE nostop" -ex run -ex bt --args)
    fi
    # exec, so $! is timeout's pid, and killing it takes the game down with it
    (
        cd "${bin_dir}" &&
        exec timeout -k 5 "${seconds}" "${cap[@]}" "${seed_env[@]}" "${soft_env[@]}" nice -n 10 \
            "${debugger[@]}" "./${bin_name}" --tst "${tst}" --autostart "${mode_args[@]}" "${args[@]}" "${test_args[@]}" \
            > "${log}" 2>&1
    ) &
    local pid=$!
    local spammed=0
    local lowmem=0
    local onmali=0
    local printed=0
    local ticks=0
    local mem_log="${log%.log}.mem"
    : > "${mem_log}"
    # this run's game, a descendant of the timeout (gdb, systemd-run and nice may sit between): never another
    #   process of the same name, i.e. the game the user is playing (pgrep -n by name killed theirs, 2026-11-14)
    run_game_pid() {
        local parents=("${pid}")
        local depth
        for depth in 1 2 3 4 5; do
            local children=()
            local parent
            for parent in "${parents[@]}"; do
                local child
                for child in $(pgrep -P "${parent}" 2> /dev/null); do
                    if [[ "$(cat /proc/${child}/comm 2> /dev/null)" == "${bin_name:0:15}" ]]; then
                        echo "${child}"
                        return
                    fi
                    children+=("${child}")
                done
            done
            [[ ${#children[@]} -eq 0 ]] && return
            parents=("${children[@]}")
        done
    }
    # kills this run's game and its timeout, nothing else
    kill_run_game() {
        local game_pid
        game_pid=$(run_game_pid)
        [[ -n "${game_pid}" ]] && kill -KILL "${game_pid}" 2> /dev/null
        kill -KILL "${pid}" 2> /dev/null
    }
    # prints new [tst] lines while it runs, so a slow test doesn't look hung
    print_tst_lines() {
        [[ "${tst}" == "list" ]] && return
        local lines
        lines=$(grep -a "\[tst\]" "${log}" 2> /dev/null | tail -n +$((printed + 1)))
        if [[ -n "${lines}" ]]; then
            echo "${lines}" | sed 's/^/    /'
            printed=$((printed + $(echo "${lines}" | wc -l)))
        fi
    }
    while kill -0 "${pid}" 2> /dev/null; do
        print_tst_lines
        if [[ $(stat -c %s "${log}" 2> /dev/null || echo 0) -gt ${log_max} ]]; then
            spammed=1
            kill -TERM "${pid}" 2> /dev/null
            sleep 2
            kill -KILL "${pid}" 2> /dev/null
            break
        fi
        local available
        available=$(awk '/^MemAvailable:/ {print $2}' /proc/meminfo)
        # trace to disk every 2s and sync it, so a freeze still leaves evidence
        if (( ticks % 4 == 0 )); then
            echo "$(date +%H:%M:%S) available_kb ${available} $(awk '/^(RssAnon|RssFile|RssShmem):/ {printf "%s %s ", $1, $2}' /proc/$(run_game_pid || true)/status 2> /dev/null)" >> "${mem_log}"
            sync "${mem_log}" 2> /dev/null
        fi
        ticks=$((ticks + 1))
        # software mode must never touch the mali device, kill it if it does
        if [[ ${gpu} == "0" ]]; then
            local game_pid
            game_pid=$(run_game_pid)
            if [[ -n "${game_pid}" ]] && ls -l /proc/${game_pid}/fd 2> /dev/null | grep -q "/dev/mali"; then
                onmali=1
                kill_run_game
                break
            fi
        fi
        if [[ -n "${available}" ]] && (( available < mem_floor_kb )); then
            lowmem=1
            kill_run_game
            break
        fi
        # half a second, or as it ends: slept whole, a test of 0.02s took 0.6
        sleep 0.5 > /dev/null 2>&1 &
        wait -n "${pid}" $! 2> /dev/null
    done
    wait "${pid}"
    local code=$?
    print_tst_lines
    # only the folders of games no longer running (named by the game's pid) and older than 4 hours: inside a
    #   sandbox with its own pid namespace every other test's pid looks dead here, so a parallel test's young
    #   folder must survive (its saves failed, end_game_cleanup's rounds came out different)
    #   their age first: asking windows for a pid takes 0.1s, hundreds of folders took a minute and a half a test
    local saves
    while IFS= read -r saves; do
        pid_alive "${saves##*_}" || rm -rf "${saves}"
    done < <(find /tmp -maxdepth 1 -type d -name 'zoxel_nosaves_*' -mmin +240 2> /dev/null)
    if [[ ${onmali} == "1" ]]; then
        echo "!! software mode opened /dev/mali, killed (use --gpu for real gpu runs)" >> "${log}"
        return 127
    fi
    if [[ ${lowmem} == "1" ]]; then
        echo "!! system memory available dropped below ${mem_floor_kb}KB, killed (see ${mem_log})" >> "${log}"
        return 126
    fi
    if [[ ${spammed} == "1" ]]; then
        echo "!! log passed ${log_max} bytes, killed (log spam)" >> "${log}"
        return 125
    fi
    return ${code}
}

# the aesthetic tests' shots (tst/aesthetic/*.bmp) to doc/screenshot/*.jpg, half size
aesthetic_convert() {
    if ! command -v magick > /dev/null; then
        echo "    !! no magick (imagemagick), captures stay in ${log_dir}/"
        return
    fi
    if [[ "$1" == "aesthetic_particles" ]]; then
        mkdir -p "${root}/doc/gifs"
        magick "${log_dir}/particles.gif" -coalesce -resize 640x -layers Optimize "${root}/doc/gifs/particles.gif" &&
            echo "    + doc/gifs/particles.gif"
        return
    fi
    mkdir -p "${root}/doc/screenshot"
    local bmp
    for bmp in "${log_dir}"/aesthetic/*.bmp; do
        [[ -f "${bmp}" ]] || continue
        local jpg="${root}/doc/screenshot/$(basename "${bmp}" .bmp).jpg"
        magick "${bmp}" -resize 50% -quality 88 "${jpg}" && echo "    + ${jpg#${root}/}"
    done
}

# a test's folder for its logs, beside its outputs: tst/<folder>/<test>/ (zox_tst_folder), else tst/
tst_dir() {
    local folder
    folder=$(grep -m 1 -aoP "\[tst\] folder: ${1} \K\S+" "${log_dir}/list.log" 2>/dev/null)
    [[ -z ${folder} ]] && { echo "${log_dir}"; return; }
    mkdir -p "${log_dir}/${folder}/${1}"
    echo "${log_dir}/${folder}/${1}"
}

# runs one test, prints its [tst] lines, keeps the log if it failed; a swept one (zox_tst_set_sweep: "[tst] sweep:
#   <name> <arg> <from> <to>") once per value, its own log each (<name>_<value>.log), failing if any run does
sweep_args=()
run_tst() {
    local tst="$1"
    local sweep
    sweep=$(cat "${log_dir}/list.log" "${log_dir}/list_render.log" 2>/dev/null | grep -m 1 -aoP "\[tst\] sweep: ${tst} \K.*")
    if [[ -z ${sweep} ]]; then
        run_tst_once "${tst}" ""
        return $?
    fi
    local arg from to value code=0
    read -r arg from to <<< "${sweep}"
    for (( value = from; value <= to; value++ )); do
        sweep_args=("${arg}" "${value}")
        run_tst_once "${tst}" "_${value}" || code=$?
    done
    sweep_args=()
    return ${code}
}

run_tst_once() {
    local tst="$1"
    local dir
    dir=$(tst_dir "${tst}")
    local log="${dir}/${tst}$2.log"
    echo "> tst [${tst}]${sweep_args[*]:+ ${sweep_args[*]}}"
    # a paired test's client, a second game beside it
    local partner_pid=""
    local partner="${tst}_client"
    local partner_log="${dir}/${partner}.log"
    if [[ " ${paired_tests[*]} " == *" ${tst} "* ]]; then
        echo "> tst [${partner}], beside it"
        run_game "${partner}" "${partner_log}" > /dev/null &
        partner_pid=$!
    fi
    run_game "${tst}" "${log}"
    local code=$?
    if [[ ${code} == "0" && " ${restart_tests[*]} " == *" ${tst} "* ]]; then
        cp "${log}" "${log%.log}_first.log"
        run_game "${tst}" "${log}"
        code=$?
    fi
    if [[ -n "${partner_pid}" ]]; then
        wait "${partner_pid}"
        local partner_code=$?
        if [[ ${partner_code} != "0" ]] || ! grep -aq "\[tst\] \[${partner}\] PASSED" "${partner_log}"; then
            echo "    !! its client failed [${partner_code}], log [${partner_log#${root}/}]"
            grep -a "\[tst\]" "${partner_log}" | tail -n 5 | sed 's/^/    | /'
            cp "${partner_log}" "${dir}/${partner}_failed_$(date +%H%M%S).log"
            [[ ${code} == "0" ]] && code=4
        else
            grep -a "\[tst\] \[${partner}\]" "${partner_log}" | tail -n 1 | sed 's/^/    /'
        fi
    fi
    # failed or not: a failure's worth a look too
    if [[ ${record} == "1" ]] && grep -aq "\[tst\] recorded \[" "${log}"; then
        bash "${root}/bsh/tests/record.sh" "${log%.log}_recording.gif" "${tst}$2" | sed 's/^/    /'
    fi
    if [[ ${debugged} == "1" ]]; then
        # gdb's exit code isn't the game's
        code=1
        grep -aq "received signal" "${log}" && code=139
    fi
    # a crash can still exit 0 (segfault handler, or gdb), only a logged pass counts
    if [[ ${code} == "0" || ${debugged} == "1" ]] && ! grep -aq "\[tst\] \[${tst}\] PASSED" "${log}"; then
        [[ ${code} == "0" ]] && code=3
    elif [[ ${debugged} == "1" ]]; then
        code=0
    fi
    if grep -aq "received signal" "${log}"; then
        grep -a -A30 "received signal" "${log}" | grep -a "^#\|signal" | head -25 | sed 's/^/    /'
    fi
    # the game's segfault handler logs a backtrace (glibc), resolve it to functions and lines
    if grep -aq "Segfault Detected" "${log}" && command -v addr2line > /dev/null; then
        echo "    !! segfault, backtrace:"
        grep -aoP "${bin_name}\(\+\K0x[0-9a-f]+" "${log}" | head -25 | \
            xargs -r addr2line -f -C -e "${bin}" | paste - - | sed 's/^/    /'
    fi
    if [[ ${code} == "0" && ${readme} == "1" && " ${aesthetic_tests[*]} " == *" ${tst} "* ]]; then
        aesthetic_convert "${tst}"
    fi
    if [[ ${code} == "125" ]]; then
        echo "    !! killed, log passed ${log_max} bytes (log spam)"
        # the spam itself is the useful part, show what repeated most
        grep -a "ERROR" "${log}" | sed 's/^.*\] \[ERROR\]/[ERROR]/' | sort | uniq -c | sort -rn | head -3 | sed 's/^/    /'
    elif [[ ${code} == "126" ]]; then
        echo "    !! killed, system memory ran low (gpu/driver memory isn't under the cgroup cap)"
        tail -n 3 "${log%.log}.mem" | sed 's/^/    /'
    elif [[ ${code} == "127" ]]; then
        echo "    !! killed, software mode opened /dev/mali"
    elif [[ ${code} == "124" || ${code} == "137" ]]; then
        echo "    !! killed after ${timeout_seconds}s (hung, or never reached its own timeout)"
    fi
    if [[ ${code} != "0" ]]; then
        # keep failed logs, the next run overwrites ${log}
        local failed_log="${dir}/${tst}$2_failed_$(date +%H%M%S).log"
        cp "${log}" "${failed_log}"
        tail -n 5 "${failed_log}" | sed 's/^/    | /'
        echo "    exit [${code}], log [${failed_log#${root}/}]"
    fi
    return ${code}
}

discover_tests() {
    local log="$1"
    local status=0
    run_game list "$log" || status=$?
    if (( status )); then
        echo "Test registry exited with status $status ($log)" >&2
        tail -n 30 "$log" >&2
        return "$status"
    fi
}

module_owners() {
    local source_module="$1" owner="$1"
    [[ $owner == _ ]] && owner=core
    printf '%s\n' "$owner"
    grep -hoP '^\s*zox_module\(\K\w+' "src/$source_module" --include='*.c' -r
}

# the names a game's tests are listed under: its own module's (zoxgame) and its sub modules'
game_owners() {
    if [[ -n $game_module ]]; then
        echo "$game_module"
    else
        grep -hoP '^\s*zox_module\(\K\w+' "gam/${zox_tst_game:-zoxel}" --include='*.c' -r
    fi
}

build_rendered_module() {
    [[ -n $render_bin ]] || return 0
    if (( build )); then
        local backend=--opengl
        local flags=(--debug)
        (( vulkan )) && backend=--vulkan
        (( release )) && flags=(--release)
        (ulimit -v 4500000; zox_extra_dflags="-Dzox_tests" nice -n 19 bash bsh/build.sh "${build_target[@]}" "$backend" "${flags[@]}" --logs --out "tst/bin/$render_target") > "$log_dir/build_render.log" 2>&1 || {
            tail -20 "$log_dir/build_render.log" >&2
            return 2
        }
    fi
    [[ -f $render_bin ]] || { echo "Missing rendered module binary $render_bin" >&2; return 2; }
}

# a module's manual test, in no list of its own: found by name, how it runs set as for the listed ones
module_manual_test() {
    local owners="$(module_owners "$module_name")" kind
    owners=${owners//$'\n'/ }
    kind=$(cat "$log_dir/list_render.log" "$log_dir/list.log" 2>/dev/null |
        grep -aoP "\[tst\] module-test: \K\S+ \S+ manual \S+" |
        awk -v owners="$owners" -v name="$1" 'index(" " owners " ", " " $1 " ") && $2 == name { print $4; exit }')
    [[ -n $kind ]] || return 1
    [[ $kind != app ]] || module_apps+=" $1"
}

list_xr_tsts() {
    grep -aoP "\[tst\] module-test: \K\S+ \S+ \S+" "${log_dir}/list.log" |
        awk '($1 == "xr" || $2 ~ /^xr_/) && ($3 == "app" || $3 == "full") { print $2 }' |
        grep -vxF -f <(grep -aoP "\[tst\] (perf|stress): \K\S+" "${log_dir}/list.log"; echo)
}

list_tsts() {
    discover_tests "${log_dir}/list.log" || return $?
    if [[ -n $module_name ]]; then
        local owners="$(module_owners "$module_name")"
        owners=${owners//$'\n'/ }
        grep -aoP "\[tst\] module-test: \K\S+ \S+ \S+" "${log_dir}/list.log" |
            awk -v owners="$owners" 'index(" " owners " ", " " $1 " ") && $3 == "headless" { print $2 }' |
            grep -vxF -f <(grep -aoP "\[tst\] (perf|stress): \K\S+" "${log_dir}/list.log"; echo)
        if (( ! module_has_app_tests )); then
            return 0
        fi
        build_rendered_module || return $?
        local bin_dir=${render_bin%/*} bin_name=${render_bin##*/} test
        discover_tests "$log_dir/list_render.log" || return $?
        module_apps=$(grep -aoP "\[tst\] module-test: \K\S+ \S+ \S+" "$log_dir/list_render.log" |
            awk -v owners="$owners" 'index(" " owners " ", " " $1 " ") && $3 == "app" { print $2 }' | paste -sd' ' -)
        for test in $module_apps; do
            awk -v owners="$owners" -v test="$test" 'NF >= 4 && $(NF-3) == "module-test:" && index(" " owners " ", " " $(NF-2) " ") && $(NF-1)==test && $NF=="app" { found=1 } END { exit !found }' "$log_dir/list_render.log" || {
                echo "Missing isolated app registration $module_name/$test" >&2
                return 2
            }
            printf '%s\n' "$test"
        done
    elif (( xr_suite )); then
        list_xr_tsts
    elif (( vulkan_suite )); then
        grep -aoP "\[tst\] vulkan: \K\S+" "${log_dir}/list.log"
    else
        local module owners
        grep -aoP "\[tst\] test: \K\S+" "${log_dir}/list.log" |
            grep -vxF -f <(
                grep -aoP "\[tst\] (perf|stress): \K\S+" "${log_dir}/list.log"
                list_xr_tsts
                grep -aoP "\[tst\] module-test: \K\S+ \S+ \S+" "${log_dir}/list.log" |
                    awk -v owners=" $(game_owners | paste -sd' ' -) " '$3 == "headless" && !index(owners, " " $1 " ") { print $2 }'    # a game's have no module build
                for module in "${verified_modules[@]}"; do
                    owners="$(module_owners "$module")"
                    owners=${owners//$'\n'/ }
                    grep -aoP "\[tst\] module-test: \K\S+ \S+ \S+" "${log_dir}/list.log" |
                        awk -v owners="$owners" 'index(" " owners " ", " " $1 " ") && $3 == "app" { print $2 }'
                done
            )
    fi
}

list_suite_tsts() {
    local registered="${log_dir}/registered.list" paired
    list_tsts > "$registered" || return $?
    local excluded=("" "${skips[@]}")
    for paired in "${paired_tests[@]}"; do
        excluded+=("${paired}_client")
    done
    # a game's tests are its modules' (gam/<game>/_.c and its sub modules), the lints the engine half's
    local games="${log_dir}/games.list" keep=(cat)
    { echo; grep -aoP "\[tst\] module-test: \K\S+ \S+" "${log_dir}/list.log" | grep -f <(game_owners | sed 's/.*/^& /') | cut -d' ' -f2; } > "$games"
    [[ $half == game ]] && keep=(grep -xF -f "$games")
    [[ $half == engine ]] && keep=(grep -vxF -f "$games")
    { printf '%s\n' "${lints[@]}"; cat "$registered"; } | "${keep[@]}" |
        grep -vxF -f <(printf '%s\n' "${excluded[@]}") || [[ $? == 1 ]]
}

if [[ "${name}" == "list" ]]; then
    list_suite_tsts
    exit $?
fi

# the source module whose suite runs a test (all --module, as CI): its headless tests, and its app tests if verified;
#  empty if the full app's suite runs it (games', tools, perf, other modules' app tests)
tst_source_module() {
    local owner kind source
    read -r owner kind < <(grep -aoP "\[tst\] module-test: \K\S+ ${1} \S+$" "${log_dir}/list.log" | awk '{ print $1, $3 }')
    grep -aqP "\[tst\] perf: ${1}$" "${log_dir}/list.log" && return 0
    [[ -z ${owner} ]] && return 0
    source=_
    [[ ${owner} != core ]] && source=$(grep -rlP "^\s*zox_module\(${owner}\)" src --include='*.c' | head -1 | cut -d/ -f2)
    if [[ ${kind} == headless || ( ${kind} == app && " ${verified_modules[*]} " == *" ${source} "* ) ]]; then
        printf '%s' "${source}"
    fi
}

# by name, a module-owned test runs in its module build (where CI runs it), --unity in the full app
if [[ ${name} != all && -z $module_name && ${unity} == 0 ]]; then
    discover_tests "${log_dir}/list.log" || exit $?
    test_module=$(tst_source_module "${name}")
    if [[ -n ${test_module} ]]; then
        echo "> [${name}] is [${test_module}]'s, its module build (--unity for the full app)"
        exec bash bsh/tst.sh "${name}" --module "${test_module}" "$@"
    fi
fi

# stress tests (zox_tst_set_stress): each alone, at their scale (run_game), none in all
if [[ "${name}" == "stress" ]]; then
    discover_tests "${log_dir}/list.log" || exit $?
    failed=0
    for tst in $(grep -aoP "\[tst\] stress: \K\S+" "${log_dir}/list.log"); do
        run_tst "${tst}" || failed=1
    done
    exit ${failed}
fi

if ! [[ "${repeat}" =~ ^[1-9][0-9]*$ ]]; then
    echo "!! --repeat needs a count above 0, got [${repeat}]"
    exit 2
fi

if [[ "${name}" != "all" && ( -n "${shard}" || ${#skips[@]} != 0 ) ]]; then
    echo "!! --shard and --skip are for all"
    exit 2
fi
if [[ "${name}" != "all" ]]; then
    if [[ -n $module_name ]]; then
        list_tsts > "${log_dir}/module_tests.list" || exit $?
        if ! grep -qxF "${name}" "${log_dir}/module_tests.list" && ! module_manual_test "${name}"; then
            echo "!! test [${name}] is not registered by [${module_name}]"
            exit 2
        fi
    fi
    if [[ ${repeat} == "1" ]]; then
        run_timed run_tst "${name}"
        exit $?
    fi
    tsts=("${name}")
else
    list_suite_tsts > "${log_dir}/suite.list" || exit $?
    mapfile -t tsts < "${log_dir}/suite.list"
    if [[ -n "${shard}" ]]; then
        shard_index="${shard%/*}"
        shard_count="${shard#*/}"
        if ! [[ "${shard_index}" =~ ^[1-9][0-9]*$ && "${shard_count}" =~ ^[1-9][0-9]*$ ]] || (( shard_index > shard_count )); then
            echo "!! --shard needs <i>/<n>, i from 1 to n, got [${shard}]"
            exit 2
        fi
        # each test's seconds from the last full run's table, the first time a name is listed
        declare -A tst_seconds=()
        while IFS=$'\t' read -r tst seconds; do
            [[ -z "${tst_seconds[${tst}]+x}" ]] && tst_seconds[${tst}]="${seconds}"
        done < <(grep -aoP '^\| `\K[^`]+` \| +[0-9.]+' "${root}/doc/stats/tests.md" | sed -E 's/` \| +/\t/')
        # the slowest first, each to the part with the least time so far (ties by name, the same split every run)
        mapfile -t tsts < <(
            for tst in "${tsts[@]}"; do
                printf '%s %s\n' "${tst}" "${tst_seconds[${tst}]:-5}"
            done | sort -k2,2rn -k1,1 | awk -v part="${shard_index}" -v parts="${shard_count}" '{
                best = 1
                for (k = 2; k <= parts; k++) if (load[k] < load[best]) best = k
                load[best] += $2
                if (best == part) print $1
            }'
        )
        echo "> shard [${shard}]"
    fi
fi
if [[ ${#tsts[@]} == 0 ]]; then
    if [[ -n $module_name ]]; then
        # a line, not an empty file: an empty one isn't uploaded, its suite counted lost (tst_report.sh skips it)
        echo "# ${module_name}: no tests" > "${zox_tst_results:-${log_dir}/results.tsv}"
        if [[ ${zox_tst_allow_empty:-0} == 1 ]]; then
            echo "> no tests registered by ${module_name}; isolation build explicitly allowed to pass"
            exit 0
        fi
        echo "!! no tests registered by ${module_name}; set zox_tst_allow_empty=1 to allow an empty suite"
        exit 2
    fi
    echo "!! no tests found, see [tst/list.log]"
    exit 2
fi
# each test's result, for CI's report: name, seconds (from start to its result, the build aside), PASSED or FAILED
results_file=""
if [[ "${name}" == "all" ]]; then
    results_file="${zox_tst_results:-${log_dir}/results.tsv}"
    # two runs on one results file wait for each other, not clobber it; the lock goes as the script exits, the file stays
    exec {results_lock_fd}>"${results_file}.lock"
    if ! flock -n "${results_lock_fd}"; then
        echo "waiting for another run on ${results_file}"
        flock "${results_lock_fd}"
    fi
    : > "${results_file}"
fi
# where a crash was: its backtrace's first functions (the crash handler's own left out), linux's segfault handler
#   logs them as <binary>(+0x...), resolved as the output above does; empty if it can't
crash_where() {
    command -v addr2line > /dev/null || return 0
    [[ -n "${bin:-}" && -f "${bin}" ]] || return 0
    local where
    where=$(grep -aoP "${bin_name}\(\+\K0x[0-9a-f]+" "${1}" | head -12 | xargs -r addr2line -f -C -e "${bin}" 2> /dev/null | \
        paste - - | awk '{ print $1 }' | grep -v -e "^??$" -e "segfault" -e "crash" -e "signal" | head -n 3 | paste -sd "<")
    [[ -n "${where}" ]] && printf ' in %s' "${where//</ < }"
}

# why a test failed, from its log: a timeout or stall, else its first failed check (a FAIL: line), else the first error
#   the game logged (not the "errors logged" or FAILED summaries, which name no cause), else its exit code's meaning
failure_reason() {
    local log
    log="$(tst_dir "${1}")/${1}.log"
    local code="${2}" line=""
    if [[ -f "${log}" ]]; then
        line=$(grep -a -m 1 -e "\[tst\] timed out waiting for" -e "\[tst\] stalled" "${log}")
        [[ -z "${line}" ]] && line=$(grep -a "\[tst\] FAIL: " "${log}" | grep -av "errors logged" | head -n 1)
        [[ -z "${line}" ]] && line=$(grep -a "\[ERROR\]" "${log}" | grep -av -e "errors logged" -e "\] FAILED" | head -n 1)
        if [[ -z "${line}" ]] && grep -aq -e "Segfault Detected" -e "received signal" "${log}"; then
            line="crashed (segfault)"
        fi
        # a crash (its handler's error line, or none): where, from its backtrace
        [[ "${line}" == *"Segfault Detected"* || "${line}" == "crashed (segfault)" ]] && line="${line}$(crash_where "${log}")"
    fi
    if [[ -z "${line}" ]]; then
        case "${code}" in
            # what it last said it waited for (the heartbeat, every few seconds), else nothing tells what hung
            124|137) line="killed after ${timeout_seconds}s, hung"
                local waiting
                waiting=$(grep -a "\[tst\] still waiting" "${log}" 2> /dev/null | tail -n 1 | sed -E 's/.*still waiting \[[0-9]+s\] for: //; s/ \(gpu buffers.*//')
                [[ -n "${waiting}" ]] && line="${line}, waiting for: ${waiting}" ;;
            125) line="killed, its log passed ${log_max} bytes" ;;
            126) line="killed, system memory ran low" ;;
            3) line="exited without a PASSED line" ;;
            *) line="exit ${code}" ;;
        esac
    fi
    # the line's message: no colours, timestamp or [ERROR], one line, no tabs, kept short
    line=$(tr -d '\033' <<< "${line}" | sed -E 's/\[[0-9;]*m//g; s/^\[[0-9:.]+\] //; s/\[ERROR\] //' | tr '\t\r\n' '   ')
    line="${line%"${line##*[![:space:]]}"}"
    printf '%s' "${line:0:200}"
}
record_result() {
    [[ -z "${results_file}" ]] && return 0
    local seconds reason=""
    seconds=$(awk -v a="${2}" -v b="${EPOCHREALTIME}" 'BEGIN { printf "%.2f", b - a }')
    [[ "${3}" != "PASSED" ]] && reason=$(failure_reason "${1}" "${4:-1}")
    printf '%s\t%s\t%s\t%s\n' "${1}" "${seconds}" "${3}" "${reason}" >> "${results_file}"
}
runs=$((${#tsts[@]} * repeat))
echo "> running [${#tsts[@]}] tests x [${repeat}] (timeout ${timeout_seconds}s, memory ${memory_max})"
passed=()
failed=()
for ((r = 1; r <= repeat; r++)); do
    [[ ${repeat} != "1" ]] && echo "> repeat [${r}/${repeat}]"
    for tst in "${tsts[@]}"; do
        started="${EPOCHREALTIME}"
        ok=0
        code=0
        if [[ "${tst}" == lint_* ]]; then
            run_timed run_lint "${tst}" && ok=1 || code=$?
        else
            run_timed run_tst "${tst}" && ok=1 || code=$?
        fi
        if [[ ${ok} == "1" ]]; then
            passed+=("${tst}")
            record_result "${tst}" "${started}" PASSED
        else
            failed+=("${tst}")
            record_result "${tst}" "${started}" FAILED "${code}"
        fi
    done
done
echo ""
echo "> passed [${#passed[@]}/${runs}]"
if [[ ${#failed[@]} != 0 ]]; then
    echo "!! failed: ${failed[*]}"
    exit 1
fi
exit 0
