#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."

all=0
if [[ ${1:-} == --all ]]; then all=1; shift; fi
case "${1:-}" in
    -h|--help) echo "Usage: bash bsh/docs/stats.sh [--all] [markdown-file-or-directory ...]"; exit 0 ;;
esac

files=()
for path in "${@:-doc}"; do
    if [[ -d "$path" ]]; then
        mapfile -d '' -O "${#files[@]}" -t files < <(find "$path" -name '*.md' -type f -print0 | sort -z)
    elif [[ -f "$path" && "$path" == *.md ]]; then
        files+=("$path")
    else
        printf 'Expected a Markdown file or directory: %s\n' "$path" >&2
        exit 2
    fi
done
if (( ! ${#files[@]} )); then echo "No Markdown files found" >&2; exit 2; fi

LC_ALL=C wc -lwc -- "${files[@]}" | awk -v all="$all" -v count="${#files[@]}" '
    function row(name, l, w, b) {
        printf "%7d %8d %9d %9d  %s\n", l, w, b, int((b + 3) / 4), name
    }
    BEGIN { printf "%7s %8s %9s %9s  %s\n", "lines", "words", "bytes", "~tokens", "path" }
    NR > count { next }
    {
        lines = $1; words = $2; bytes = $3
        sub(/^[ \t]*[0-9]+[ \t]+[0-9]+[ \t]+[0-9]+ /, "")
        if (all || count == 1) row($0, lines, words, bytes)
        dir = $0
        sub(/[^/]*$/, "", dir)
        if (!all && match(dir, /^doc\/[^/]+\//)) dir = substr(dir, 1, RLENGTH)
        if (!(dir in sum_bytes)) dirs[++n] = dir
        sum_lines[dir] += lines
        sum_words[dir] += words
        sum_bytes[dir] += bytes
        total_lines += lines; total_words += words; total_bytes += bytes
    }
    END {
        for (i = 1; i <= n; i++) {
            dir = dirs[i]
            row(dir == "" ? "./" : dir, sum_lines[dir], sum_words[dir], sum_bytes[dir])
        }
        row("total", total_lines, total_words, total_bytes)
    }'
