#!/usr/bin/env bash
# Clears build caches no build used for days: obj/<key>/ (bsh/build.sh), a folder for each mix of flags, only compiled copies
#   bash bsh/devops/clear_cache.sh [--list] [--days <n>]   (3 unless said; --list only says what would go)
#   - a build marks its folder as it uses it (its file `used`), then clears the others: a cache hit writes nothing else
#   - only folders named by a key (64 hex digits) right under this checkout's obj/, never through a link
#   - not in objects.sh: it's part of the key, a change there starts every cache again
set -uo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/../.." || exit 1
days=3
list=0
while [[ $# -gt 0 ]]; do
    case "$1" in
        --list) list=1; shift ;;
        --days) days="$2"; shift 2 ;;
        *) echo "unknown argument [$1]"; exit 1 ;;
    esac
done
[[ ${days} =~ ^[0-9]+$ && -d obj && ! -L obj ]] || exit 0
cleared=0
for folder in obj/*; do
    [[ ${folder} =~ ^obj/[0-9a-f]{64}$ && -d ${folder} && ! -L ${folder} ]] || continue
    # used lately: its mark, or one from before there were marks by its files
    [[ -n $(find -P "${folder}" -type f -newermt "${days} days ago" -print -quit) ]] && continue
    cleared=$((cleared + 1))
    if [[ ${list} == 1 ]]; then
        du -sm "${folder}"
    else
        find -P "${folder}" -depth -delete
    fi
done
[[ ${cleared} == 0 ]] || echo "[${cleared}] build caches unused for [${days}] days $([[ ${list} == 1 ]] && echo "would go" || echo "cleared")"
