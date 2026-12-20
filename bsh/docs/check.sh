#!/usr/bin/env bash
# Check local Markdown destinations and concrete repository paths in inline code.
set -euo pipefail
cd "$(dirname "$0")/../.."

limit=15
if [[ ${1:-} == --all ]]; then
    limit=0
    shift
fi
case "${1:-}" in
    -h|--help) echo "Usage: bash bsh/docs/check.sh [--all] [markdown-file-or-directory ...]"; exit 0 ;;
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
if (( ! ${#files[@]} )); then
    echo "No Markdown files found" >&2
    exit 2
fi
awk -v limit="$limit" -v documents="${#files[@]}" -f bsh/docs/check.awk "${files[@]}"
