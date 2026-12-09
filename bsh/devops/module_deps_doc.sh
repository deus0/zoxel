#!/usr/bin/env bash
set -euo pipefail
cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.."

report=$(mktemp)
trap 'rm -f "$report"' EXIT
bash bsh/devops/module_deps.sh > "$report"
mkdir -p doc/stats
out="doc/stats/dependencies.md"

printf '# Module dependencies\n\nGenerated from source by `bash bsh/devops/module_deps_doc.sh`; do not edit.\n\n' > "$out"
declare -a modules=()
declare -A seen=()
declare -A dependencies=()
while IFS= read -r line; do
    if [[ $line =~ ^([a-zA-Z_][a-zA-Z_0-9]*)\ -\>\ ([a-zA-Z_][a-zA-Z_0-9]*) ]]; then
        consumer="${BASH_REMATCH[1]}"
        provider="${BASH_REMATCH[2]}"
        key="$consumer $provider"
        if [[ -z ${seen[$key]+x} ]]; then
            seen[$key]=1
            if [[ -z ${dependencies[$consumer]+x} ]]; then
                modules+=("$consumer")
                dependencies[$consumer]="$provider"
            else
                dependencies[$consumer]+=" $provider"
            fi
        fi
    fi
done < "$report"
for module in "${modules[@]}"; do
    printf -- '- `%s`:' "$module" >> "$out"
    for provider in ${dependencies[$module]}; do
        printf -- ' `%s`' "$provider" >> "$out"
    done
    printf '\n' >> "$out"
done
