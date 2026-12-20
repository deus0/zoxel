#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."

limit=15
headings=0
while (( $# )); do
    case "$1" in
        --all) limit=0; shift ;;
        --headings) headings=1; shift ;;
        -h|--help) echo "Usage: bash bsh/docs/find.sh [--all] [--headings] [--] regex [path ...]"; exit 0 ;;
        --) shift; break ;;
        *) break ;;
    esac
done
if (( ! $# )); then echo "Expected a search expression (see --help)" >&2; exit 2; fi
pattern=$1
shift
if (( ! $# )); then set -- doc; fi

search() {
    local -a status
    if (( headings )); then
        rg --no-config -n --column --with-filename --color never -i -g '*.md' -e "$pattern" -- "$@" |
            rg --no-config --color never -e '^.*:[0-9]+:[0-9]+: {0,3}#{1,6}[[:space:]]'
        status=("${PIPESTATUS[@]}")
        if (( status[0] > 1 )); then return "${status[0]}"; fi
        return "${status[1]}"
    fi
    rg --no-config -n --column --with-filename --color never -i -g '*.md' -e "$pattern" -- "$@"
}

set +e
search "$@" | LC_ALL=C awk -v limit="$limit" '
    !limit || NR <= limit {
        if (!match($0, /:[0-9]+:[0-9]+:/)) { print; next }
        location = substr($0, 1, RSTART - 1)
        split(substr($0, RSTART + 1, RLENGTH - 2), position, ":")
        excerpt = substr($0, RSTART + RLENGTH)
        if (limit && length(excerpt) > 180) {
            start = position[2] > 60 ? position[2] - 60 : 1
            excerpt = (start > 1 ? "..." : "") substr(excerpt, start, 177) \
                (length(excerpt) - start >= 177 ? "..." : "")
        }
        printf "%s:%s:%s\n", location, position[1], excerpt
    }
    END { if (limit && NR > limit) printf "... %d more matches (use --all)\n", NR - limit }
'
status=("${PIPESTATUS[@]}")
if (( status[1] )); then exit "${status[1]}"; fi
exit "${status[0]}"
