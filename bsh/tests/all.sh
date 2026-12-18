#!/usr/bin/env bash
# Build once and run native test shards in parallel, a shard for every two cores by default (zox_tst_jobs).
set -euo pipefail
cd "$(dirname "$0")/../.."

results_dir="${zox_tst_dir:-tst}"
mkdir -p "$results_dir"
export zox_tst_out="${zox_tst_out:-tst_$(basename "$results_dir")}"
# Share the host's CPUs across the games and their software renderers.
cores=$(getconf _NPROCESSORS_ONLN 2>/dev/null || echo 8)
# half the cores: each game also renders in software, a shard a core oversubscribed it (2026-12-12, 16 cores: 16
#  shards took 17 minutes, 55 tests timed out; 8 shards took 14, 3 failed)
half=$((cores / 2))
workers="${zox_tst_jobs:-$((half > 1 ? half : 1))}"
if ! [[ $workers =~ ^[1-9][0-9]*$ ]]; then
    echo "zox_tst_jobs needs a positive worker count, got [$workers]" >&2
    exit 2
fi
worker_cores=$((cores / workers))
export zox_cores="${zox_cores:-$((worker_cores > 1 ? worker_cores : 1))}"
export LP_NUM_THREADS="${LP_NUM_THREADS:-1}"
# Loaded hosts need longer guards; these scale timeouts only, never the assertions or simulation.
export zox_tst_timeout="${zox_tst_timeout:-$((200 + workers * 25))}"
# Tests' own timeouts and stall times scale with each worker's load, not the worker count: a core each (the default)
#  runs a test about as fast as alone, 2x covers the load (CI's slowest test used 1.2x its timeout); past the cores
#  (zox_tst_jobs) it scales with the oversubscription. A stuck test fails in 40s (its stall) rather than minutes.
load=$(( (workers + cores - 1) / cores ))
timescale_args=()
[[ " $* " == *" --tst-timescale "* ]] || timescale_args=(--tst-timescale "$(( 2 * load ))")
# Each shard runs from the same binary, with separate logs and fixture files.
zox_tst_dir="$results_dir" bash bsh/tst.sh list --skip lint_builds "$@" > "$results_dir/discovery.log" || {
    echo "Test discovery failed. See $results_dir/discovery.log" >&2
    tail -n 30 "$results_dir/discovery.log" >&2
    exit 1
}
mapfile -t discovered < <(awk '/^[a-z][a-z0-9_]*$/ { print }' "$results_dir/discovery.log")
if (( ${#discovered[@]} == 0 )); then
    if [[ ${zox_tst_allow_empty:-0} == 1 ]]; then
        # a line, not no file: CI uploads it, the report counts the suite run, not lost (tst_report.sh)
        [[ -n ${zox_tst_results:-} ]] && echo "# no tests" > "$zox_tst_results"
        echo "No tests discovered; empty suite explicitly allowed."
        exit 0
    fi
    echo "No tests discovered; set zox_tst_allow_empty=1 to allow an empty suite." >&2
    exit 2
fi
echo "Discovered ${#discovered[@]} tests."
if (( workers > ${#discovered[@]} )); then
    workers=${#discovered[@]}
fi

pids=()
for ((shard = 1; shard <= workers; shard++)); do
    shard_dir="$results_dir/shard_$shard"
    mkdir -p "$shard_dir"
    results="$results_dir/results_${shard}.tsv"
    : > "$results"
    # A game host searches eight consecutive ports (zox_net_host_ports).
    port=$(( ${zox_tst_net_port:-23460} + (shard - 1) * 8 ))
    echo "Starting shard $shard/$workers ($shard_dir/run.log)"
    zox_tst_dir="$shard_dir" zox_tst_results="$results" zox_tst_net_port="$port" \
        bash bsh/tst.sh all --nobuild --shard "$shard/$workers" --skip lint_builds "$@" "${timescale_args[@]}" --net-port "$port" \
        > "$shard_dir/run.log" 2>&1 &
    pids+=("$!")
done

failed=()
for index in "${!pids[@]}"; do
    shard=$((index + 1))
    if ! wait "${pids[index]}"; then
        failed+=("$shard/$workers")
    fi
    echo "--- shard $shard/$workers ($results_dir/shard_$shard/run.log) ---"
    cat "$results_dir/shard_$shard/run.log"
done
if [[ -n ${zox_tst_results:-} ]]; then
    : > "$zox_tst_results"
    for ((shard = 1; shard <= workers; shard++)); do
        cat "$results_dir/results_${shard}.tsv" >> "$zox_tst_results"
    done
fi
completed=0
passed_results=0
failed_results=0
for ((shard = 1; shard <= workers; shard++)); do
    while IFS=$'\t' read -r test seconds result reason; do
        [[ -n $test ]] || continue
        completed=$(( completed + 1 ))
        if [[ $result == PASSED ]]; then
            passed_results=$(( passed_results + 1 ))
        else
            failed_results=$(( failed_results + 1 ))
        fi
    done < "$results_dir/results_${shard}.tsv"
done
echo "Completed ${completed} tests across ${workers} shards: ${passed_results} passed, ${failed_results} failed."
if (( completed != ${#discovered[@]} )); then
    echo "Test accounting mismatch: discovered ${#discovered[@]}, completed ${completed}." >&2
    exit 1
fi
if (( ${#failed[@]} )); then
    echo "Failed shards: ${failed[*]}" >&2
    exit 1
fi
echo "All $workers shards passed."
