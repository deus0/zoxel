#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."

all=0
if [[ ${1:-} == --all ]]; then all=1; shift; fi
case "${1:-}" in
    -h|--help) echo "Usage: bash bsh/docs/stats.sh [--all] [markdown-file-or-directory ...]"; exit 0 ;;
esac
source bsh/docs/files.sh

row() {
    printf '%7d %8d %9d %9d  %s\n' "$2" "$3" "$4" "$(( ($4 + 3) / 4 ))" "$1"
}

counts=$(LC_ALL=C wc -lwc -- "${files[@]}")
declare -A sum_lines sum_words sum_bytes
dirs=()
total_lines=0 total_words=0 total_bytes=0
printf '%7s %8s %9s %9s  %s\n' lines words bytes '~tokens' path
for path in "${files[@]}"; do
    read -r lines words bytes _ <<< "${counts%%$'\n'*}"
    counts=${counts#*$'\n'}
    if (( all || ${#files[@]} == 1 )); then row "$path" "$lines" "$words" "$bytes"; fi
    dir=./
    if [[ $path == */* ]]; then dir=${path%/*}/; fi
    if (( ! all )) && [[ $dir =~ ^doc/[^/]+/ ]]; then dir=${BASH_REMATCH[0]}; fi
    if [[ -z ${sum_bytes[$dir]:-} ]]; then dirs+=("$dir"); fi
    sum_lines[$dir]=$(( ${sum_lines[$dir]:-0} + lines ))
    sum_words[$dir]=$(( ${sum_words[$dir]:-0} + words ))
    sum_bytes[$dir]=$(( ${sum_bytes[$dir]:-0} + bytes ))
    total_lines=$((total_lines + lines))
    total_words=$((total_words + words))
    total_bytes=$((total_bytes + bytes))
done
for dir in "${dirs[@]}"; do
    row "$dir" "${sum_lines[$dir]}" "${sum_words[$dir]}" "${sum_bytes[$dir]}"
done
row total "$total_lines" "$total_words" "$total_bytes"
