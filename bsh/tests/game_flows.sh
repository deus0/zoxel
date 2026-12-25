#!/usr/bin/env bash
# The long whole game tests, manual ones out of every suite: saves, two players, a game left and ended. Run before a push
#   bash bsh/tests/game_flows.sh [any bsh/tst.sh arguments]
set -uo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/../.."
code=0
run() {
    local start=${SECONDS} result=PASSED
    bash bsh/tst.sh "$@" </dev/null >/dev/null 2>&1 || { result=FAILED; code=1; }
    printf '%-34s %s %is\n' "$1${2:+ $2}" "${result}" $((SECONDS - start))
}
for name in player_game_saves player_game_saves_npcs player_save_lost journal_failed split_screen exit_game end_game_cleanup; do
    run "${name}" "$@"
done
run end_game_cleanup --vulkan "$@"     # leaving crashed on vulkan alone
exit ${code}
