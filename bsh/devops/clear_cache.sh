#!/usr/bin/env bash
# Clears what builds and tests left behind and nothing used for days, on each build (bsh/build.sh)
#   bash bsh/devops/clear_cache.sh [--list] [--days <n>]   (--list only says what would go, --days for all three)
#   - obj/<key>/, 1 day: a folder for each mix of flags, only compiled copies. A build marks its own as it uses it (its
#     file `used`): a cache hit writes nothing else. Only folders named by a key (64 hex digits)
#   - tst/bin/tst_<name>/, 1 day: a test build's program, marked the same way
#   - tst/, 3 days: pictures, sounds, logs and raw data of tests, by their extension. Scripts and notes stay, and out/
#   - only in this checkout, never through a link
#   - not in objects.sh: it's part of the key, a change there starts every cache again
set -uo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/../.." || exit 1
build_days=1
output_days=3
list=0
while [[ $# -gt 0 ]]; do
    case "$1" in
        --list) list=1; shift ;;
        --days) build_days="$2"; output_days="$2"; shift 2 ;;
        *) echo "unknown argument [$1]"; exit 1 ;;
    esac
done
[[ ${build_days} =~ ^[0-9]+$ && ${output_days} =~ ^[0-9]+$ ]] || exit 1
word=$([[ ${list} == 1 ]] && echo "would go" || echo "cleared")

# folders right under one, named by a pattern, with no file newer than build_days
clear_folders() {
    local parent="$1" pattern="$2" what="$3" cleared=0 folder
    [[ -d ${parent} && ! -L ${parent} ]] || return 0
    for folder in "${parent}"/*; do
        [[ ${folder#"${parent}"/} =~ ${pattern} && -d ${folder} && ! -L ${folder} ]] || continue
        [[ -n $(find -P "${folder}" -type f -newermt "${build_days} days ago" -print -quit) ]] && continue
        cleared=$((cleared + 1))
        if [[ ${list} == 1 ]]; then
            du -sm "${folder}"
        else
            find -P "${folder}" -depth -delete
        fi
    done
    [[ ${cleared} == 0 ]] || echo "[${cleared}] ${what} unused for [${build_days}] days ${word}"
}

clear_outputs() {
    [[ -d tst && ! -L tst ]] || return 0
    local cleared action=(-delete)
    [[ ${list} == 1 ]] && action=()
    cleared=$(find -P tst -regextype posix-extended -type f ! -path 'tst/bin/*' ! -newermt "${output_days} days ago" \
        -regex '.*\.(bmp|png|ppm|gif|wav|csv|tsv|log|mem|vox|zvox)' \
        -printf '%s\n' "${action[@]}" | { files=0 bytes=0; while read -r size; do
            files=$((files + 1)); bytes=$((bytes + size)); done; echo "${files} $((bytes / 1048576))"; })
    [[ ${cleared%% *} == 0 ]] || echo "[${cleared%% *}] test outputs of [${cleared##* }] mb older than [${output_days}] days ${word}"
}

[[ -L tst ]] || clear_folders tst/bin '^tst_[A-Za-z0-9_-]+$' "test builds"
clear_folders obj '^[0-9a-f]{64}$' "build caches"
clear_outputs
