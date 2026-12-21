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

source bsh/docs/files.sh
source bsh/docs/check-links.sh
for file in "${files[@]}"; do check_document "$file"; done
if (( limit && errors > limit )); then
    printf '... %d more issues (use --all)\n' "$((errors - limit))"
fi
printf '%d documents, %d local references, %d issues\n' "${#files[@]}" "$checked" "$errors"
(( ! errors ))
