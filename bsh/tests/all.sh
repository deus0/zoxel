#!/usr/bin/env bash
# Build once and run native test shards in parallel, using all available CPUs by default.
set -euo pipefail
cd "$(dirname "$0")/../.."

results_dir="${zox_tst_dir:-tst}"
mkdir -p "$results_dir"
export zox_tst_out="${zox_tst_out:-tst_$(basename "$results_dir")}"
# Share the host's CPUs across the games and their software renderers.
cores=$(getconf _NPROCESSORS_ONLN 2>/dev/null || echo 8)
workers="${zox_tst_jobs:-$cores}"
if ! [[ $workers =~ ^[1-9][0-9]*$ ]]; then
    echo "zox_tst_jobs needs a positive worker count, got [$workers]" >&2
    exit 2
fi
worker_cores=$((cores / workers))
export zox_cores="${zox_cores:-$((worker_cores > 1 ? worker_cores : 1))}"
export LP_NUM_THREADS="${LP_NUM_THREADS:-1}"
# Loaded hosts need longer guards; these scale timeouts only, never the assertions or simulation.
export zox_tst_timeout="${zox_tst_timeout:-$((200 + workers * 25))}"
timescale_args=()
[[ " $* " == *" --tst-timescale "* ]] || timescale_args=(--tst-timescale "$workers")
# Each shard runs from the same binary, with separate logs and fixture files.
zox_tst_dir="$results_dir" bash bsh/tst.sh list "$@" > "$results_dir/discovery.log" || {
    echo "Test discovery failed. See $results_dir/discovery.log" >&2
    exit 1
}
mapfile -t discovered < <(awk '/^[a-z][a-z0-9_]*$/ { print }' "$results_dir/discovery.log")
if (( ${#discovered[@]} == 0 )); then
    echo "No tests discovered; isolation build passed."
    exit 0
fi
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
    if ! wait "${pids[index]}"; then
        failed+=("$((index + 1))/$workers")
    fi
done
if [[ -n ${zox_tst_results:-} ]]; then
    : > "$zox_tst_results"
    for ((shard = 1; shard <= workers; shard++)); do
        cat "$results_dir/results_${shard}.tsv" >> "$zox_tst_results"
    done
fi
if (( ${#failed[@]} )); then
    echo "Failed shards: ${failed[*]}" >&2
    for failed_shard in "${failed[@]}"; do
        shard=${failed_shard%/*}
        echo "--- shard $failed_shard ($results_dir/shard_$shard/run.log) ---" >&2
        tail -n 100 "$results_dir/shard_$shard/run.log" >&2
    done
    exit 1
fi
echo "All $workers shards passed."
