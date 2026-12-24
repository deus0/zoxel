#!/usr/bin/env bash
# Runs a command in one of the machine's test slots, waiting for one: a fixed few run at once, whatever the worktree
#   bash bsh/tests/slot.sh [--alone] <command> [args]
#   - zox_tst_slots=<n>: how many (3 unless said, 0 none), the same for everyone at once
#   - --alone: waits for every slot, so nothing else runs beside it (measuring speed)
#   - a slot is a lock on a file of the user's, held until the command and all it started end: none to clean up
#   - bsh/tst.sh takes one by itself; a run started inside a slot runs in it (zox_tst_slot)
set -uo pipefail
alone=0
[[ ${1:-} == --alone ]] && { alone=1; shift; }
slots="${zox_tst_slots:-3}"
if [[ -n ${zox_tst_slot:-} || ${slots} == 0 ]] || ! command -v flock > /dev/null; then
    # named, or bsh/tst.sh asks for one again for ever (git bash has no flock)
    export zox_tst_slot="${zox_tst_slot:-none}"
    exec "$@"
fi
# the same for every run: not XDG_RUNTIME_DIR, which some shells have and others not
folder=/tmp
[[ -w /run/user/${UID} ]] && folder="/run/user/${UID}"
# the door: a run waiting to be alone holds it, or the slots it's waiting for would be taken again
exec {door}> "${folder}/zoxel_tst_door_${UID}.lock"
flock "${door}"
if [[ ${alone} == 1 ]]; then
    for ((i = 0; i < slots; i++)); do
        exec {held}> "${folder}/zoxel_tst_slot_${UID}_${i}.lock"
        flock "${held}"
    done
    export zox_tst_slot=all
else
    while [[ -z ${zox_tst_slot:-} ]]; do
        for ((i = 0; i < slots; i++)); do
            exec {held}> "${folder}/zoxel_tst_slot_${UID}_${i}.lock"
            if flock -n "${held}"; then
                export zox_tst_slot="${i}"
                break
            fi
            exec {held}>&-
        done
        [[ -z ${zox_tst_slot:-} ]] && sleep 0.2
    done
fi
exec {door}>&-
exec "$@"
