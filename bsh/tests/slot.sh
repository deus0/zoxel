#!/usr/bin/env bash
# Runs a command when the machine has room for one more test, whatever the worktree: as many at once as it takes
#   bash bsh/tests/slot.sh [--alone] <command> [args]
#   - room: its processor under 75% busy and 2GB of memory free, whatever uses them (a build, the game being played)
#       (zox_tst_busy=<percent>, zox_tst_free=<MB>); with no other test running there's always room for one
#   - first come first served, a second and a half apart: the last one's load is seen before the next starts
#   - zox_tst_slots=<n>: at most n (half the processor's threads unless said), 0 doesn't wait at all
#   - --alone: waits for the others to end, none starts beside it (measuring speed)
#   - bsh/tst.sh does this by itself; a run started inside one runs in it (zox_tst_slot)
#   - a run is an empty file, its name all there is to it: <waiting, running or alone>_<time>_<pid>_<ticks>.
#       Its process gone (or another by its pid: begun well after those ticks), it doesn't count and the next run renames it for itself: no lock left held, nothing to clean
#       up (git bash has no flock)
set -uo pipefail
state=running
[[ ${1:-} == --alone ]] && { state=alone; shift; }
threads="$(nproc 2> /dev/null || echo 6)"
most="${zox_tst_slots:-$(( (threads + 1) / 2 ))}"
if [[ -n ${zox_tst_slot:-} || ${most} == 0 ]]; then
    # named, or bsh/tst.sh asks for one again for ever
    export zox_tst_slot="${zox_tst_slot:-none}"
    exec "$@"
fi
# the same for every run: not XDG_RUNTIME_DIR, which some shells have and others not
folder=/tmp
[[ -w /run/user/${UID} ]] && folder="/run/user/${UID}"
folder="${folder}/zoxel_tst_${UID}"
mkdir -p "${folder}"

rate="$(getconf CLK_TCK 2> /dev/null || echo 100)"     # ticks a second: 1000 on windows
# when a process began into `start`, in ticks since the machine did, empty if it's gone
find_start() {
    local stat="" fields
    start=""
    kill -0 "${1}" 2> /dev/null || return 0
    { read -r stat < "/proc/${1}/stat"; } 2> /dev/null
    read -r -a fields <<< "${stat##*) }"
    start="${fields[19]:-0}"
}
# the runs going into `running`, oldest first, and `gone`, names to use again
find_runs() {
    running=()
    gone=()
    local file kind time pid was
    for file in "${folder}"/*_*_*_*; do
        [[ -e ${file} ]] || continue
        IFS=_ read -r kind time pid was <<< "${file##*/}"
        find_start "${pid}"
        # 10 seconds' grace: on windows it begins again as it becomes its command (exec)
        if [[ -z ${start} ]] || (( start > was + 10 * rate )); then
            gone+=("${file}")
        elif [[ ${kind} != waiting ]]; then
            running+=("${file}")
        fi
    done
}
ticks() {
    awk '/^cpu /{ for (k = 2; k <= 9; k++) all += $k; print all, $5 + $6 }' /proc/stat 2> /dev/null
}
# has it room for one more, else `why` not
has_room() {
    local free before after busy
    free=$(awk '/^MemAvailable:/{ a = $2 } /^MemFree:/{ f = $2 } END { print int((a ? a : f) / 1024) }' /proc/meminfo 2> /dev/null)
    if [[ -n ${free} ]] && (( free < ${zox_tst_free:-2000} )); then
        why="only ${free}MB of memory free"
        return 1
    fi
    before=$(ticks)
    sleep 0.7
    after=$(ticks)
    busy=$(awk 'NF == 4 && $3 > $1 { print int(100 * (1 - ($4 - $2) / ($3 - $1))) }' <<< "${before} ${after}")
    if [[ -n ${busy} ]] && (( busy >= ${zox_tst_busy:-75} )); then
        why="the processor's ${busy}% busy"
        return 1
    fi
}

now="${EPOCHREALTIME/[^0-9]/}"
find_start $$
mine="${folder}/waiting_${now}_$$_${start}"
find_runs
for file in "${gone[@]}"; do
    mv "${file}" "${mine}" 2> /dev/null && break
done
[[ -e ${mine} ]] || : > "${mine}"
told=0
while true; do
    # only the first in line looks for room: the rest look whether the one before them is there still, a look at a
    #   folder's names (28 waiting that each looked took a third of the processor)
    ahead=0
    for file in "${folder}"/waiting_*; do
        [[ ${file} < ${mine} ]] || break
        IFS=_ read -r _ _ pid _ <<< "${file##*/}"
        kill -0 "${pid}" 2> /dev/null && ahead=$((ahead + 1))
        (( ahead > 1 )) && break
    done
    if (( ahead > 0 )); then
        [[ ${told} == 0 ]] && echo "> waiting for room: others asked first"
        told=1
        # the next in line looks more often
        if (( ahead > 1 )); then sleep 3; else sleep 0.5; fi
        continue
    fi
    find_runs
    why=""
    if (( ${#running[@]} == 0 )); then
        break
    elif [[ ${state} == alone ]]; then
        why="it runs alone"
    elif [[ ${running[*]} == */alone_* ]]; then
        why="one's running alone"
    elif (( ${#running[@]} >= most )); then
        why="${#running[@]} are running"
    else
        IFS=_ read -r _ last _ <<< "${running[-1]##*/}"
        if (( ${EPOCHREALTIME/[^0-9]/} - last < 1500000 )); then
            sleep 0.3
            continue
        fi
        has_room && break
    fi
    [[ ${told} == 0 ]] && echo "> waiting for room: ${why}"
    told=1
    sleep 0.3
done
read -r up _ < /proc/uptime 2> /dev/null || up=0.00
export zox_tst_slot="${state}_${EPOCHREALTIME/[^0-9]/}_$$_$(( 10#${up/./} * rate / 100 ))"
mv "${mine}" "${folder}/${zox_tst_slot}"
# this process is the command's now: its file counts till that ends
exec "$@"
