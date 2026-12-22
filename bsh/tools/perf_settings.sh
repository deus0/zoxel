#!/usr/bin/env bash
# Each rendering setting's cost: perf_terrain with it off, standing still (idle) and flying (stream), fps and slowest frame
#   bash bsh/tool.sh perf_settings --bin bin/perf_vk/perf_vk.bin          (that build: doc/stats/metrics.md)
#   options: --seconds <n> a run (40), --far "<list>" ("8 16"), --only "<list>" of all_on nooutlines nobloom nohdr all_off
#   each run's log in tst/profile/settings/. Compare runs on a quiet machine only
set -euo pipefail
cd "$(dirname "$0")/../.."
bin="" seconds=40 fars="8 16" only="all_on nooutlines nobloom nohdr all_off"
while [[ $# -gt 0 ]]; do
    case "$1" in
        --bin) bin="$2" ;;
        --seconds) seconds="$2" ;;
        --far) fars="$2" ;;
        --only) only="$2" ;;
        *) echo "!! unknown option [$1]" >&2; exit 2 ;;
    esac
    shift 2
done
[[ -f "${bin}" ]] || { echo "!! needs --bin, a vulkan build with the tests (doc/stats/metrics.md)" >&2; exit 2; }
logs="tst/profile/settings"
mkdir -p "${logs}"
failed=0
for far in ${fars}; do
    for setting in ${only}; do
        case "${setting}" in
            all_on) args=(--outlines --bloom --hdr) ;;
            nooutlines) args=(--nooutlines --bloom --hdr) ;;
            nobloom) args=(--outlines --nobloom --hdr) ;;
            nohdr) args=(--outlines --bloom --nohdr) ;;
            all_off) args=(--nooutlines --nobloom --nohdr) ;;
            *) echo "!! unknown setting [${setting}]" >&2; exit 2 ;;
        esac
        bash bsh/tools/profile.sh --bin "${bin}" --tst perf_terrain --stress --far "${far}" --seconds "${seconds}" --novsync \
            "${args[@]}" > /dev/null
        log="${logs}/${setting}_${far}.log"
        cp tst/profile/profile.log "${log}"
        for phase in idle stream; do
            line=$(grep -a "report \[${phase}\]: .*frames, fps" "${log}" | sed -E \
                's/.*: \[([0-9]+)\] frames, fps \[([0-9.]+)\].*median \[([^]]*)\].*slowest \[([^]]*)\].*/\2 fps, median \3, slowest \4 (\1 frames)/' || true)
            [[ -n "${line}" ]] || { line="!! never got there, more --seconds? ${log}"; failed=1; }
            printf 'far %-3s %-11s %-7s %s\n' "${far}" "${setting}" "${phase}" "${line}"
        done
    done
done
exit "${failed}"
