#!/bin/bash
# Game tests: the game played as a player would (input, a whole game: right click an npc, talk it through), slow and
#   broad, kept out of the regular tests (bsh/tst.sh all) and pre release runs. The logic under each has its own tests.
#   A test is made one with zox_tst_set_game(name) (src/_/tst/_.c), listed as "[tst] game: <name>".
#   bash bsh/game_tests/run.sh             every game test
#   bash bsh/game_tests/run.sh list        list them
#   bash bsh/game_tests/run.sh npc_talk    one; other arguments go to bsh/tst.sh (--gpu, --vulkan, --nobuild..)
#   bash bsh/game_tests/run.sh all --skip gpu_restore_android --nobuild
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
tst="${root}/bsh/tst.sh"
log_dir="${zox_tst_dir:-${root}/tst}"
name="${1:-all}"
[[ $# -gt 0 ]] && shift

list_games() {
    bash "${tst}" list "$@" > /dev/null || return $?
    grep -aoP "\[tst\] game: \K\S+" "${log_dir}/list.log"
}

if [[ "${name}" == "list" ]]; then
    list_games "$@"
    exit $?
fi
if [[ "${name}" != "all" ]]; then
    bash "${tst}" "${name}" "$@"
    exit $?
fi
declare -A skip=()
args=()
while (( $# )); do
    if [[ $1 == --skip ]]; then
        if [[ ! ${2:-} =~ ^[a-zA-Z0-9_]+$ ]]; then
            echo '!! --skip needs a game test name' >&2
            exit 2
        fi
        skip[$2]=1
        shift 2
    else
        args+=("$1")
        shift
    fi
done
game_list=$(list_games "${args[@]}")
if [[ -z $game_list ]]; then
    echo "!! no game tests found, see [${log_dir}/list.log]"
    exit 2
fi
mapfile -t games <<< "$game_list"
for game in "${!skip[@]}"; do
    if ! grep -Fxq -- "$game" <<< "$game_list"; then
        echo "!! unknown game test to skip: $game" >&2
        exit 2
    fi
done
failed=()
skipped=()
for game in "${games[@]}"; do
    if [[ ${skip[$game]+yes} ]]; then
        printf '> skipping [%s]\n' "$game"
        skipped+=("$game")
        continue
    fi
    bash "${tst}" "$game" "${args[@]}" || failed+=("$game")
done
run_count=$((${#games[@]} - ${#skipped[@]}))
echo "> game tests: [$(($run_count - ${#failed[@]}))/$run_count] passed${failed:+, failed: ${failed[*]}}${skipped:+, skipped: ${skipped[*]}}"
[[ ${#failed[@]} == 0 ]]
