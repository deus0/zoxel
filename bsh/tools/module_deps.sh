#!/usr/bin/env bash
set -euo pipefail
cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.."

# Dependencies follow generated module order; no hand-maintained allow-list.
manifest="bsh/tools/module_dependencies.txt"
trap 'rm -f "$manifest"' EXIT
printf '_\n' > "$manifest"
modules=("_")
while IFS= read -r line; do
    if [[ $line =~ ^#include\ \"([a-zA-Z_][a-zA-Z_0-9]*)/_\.c\" ]]; then
        module="${BASH_REMATCH[1]}"
        printf '%s' "$module" >> "$manifest"
        for dependency in "${modules[@]}"; do
            printf ' %s' "$dependency" >> "$manifest"
        done
        printf '\n' >> "$manifest"
        modules+=("$module")
    fi
done < src/modules.c

python3 bsh/tools/module_deps.py "$@"
