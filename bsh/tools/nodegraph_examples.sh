#!/usr/bin/env bash
# Generate the reusable graph examples and collect preview timings.
set -euo pipefail
cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.."

seed=666
build=()
while (($#)); do
    case "$1" in
        --seed)
            if (($# < 2)) || [[ ! "$2" =~ ^[0-9]+$ ]]; then
                printf '%s\n' '--seed requires a nonnegative integer' >&2
                exit 2
            fi
            seed=$2
            shift 2 ;;
        --nobuild) build=(--nobuild); shift ;;
        --help|-h)
            printf '%s\n' 'Usage: bash bsh/tool.sh nodegraph_examples [--seed N] [--nobuild]'
            exit ;;
        *) printf 'Unknown option: %s\n' "$1" >&2; exit 2 ;;
    esac
done
seed=${seed#"${seed%%[!0]*}"}
seed=${seed:-0}

graphs=raw/graphs
output="out/graph-examples/seed-$seed"
mkdir -p -- "$output"
exec {examples_lock}>"$output/.examples.lock"
if ! flock -n "$examples_lock"; then
    printf 'An examples run already owns %s\n' "$output" >&2
    exit 2
fi
printf 'example\tgeneration_ms\tpreview_ms\n' > "$output/timings.tsv"

generate() {
    local name=$1
    shift
    bash bsh/tool.sh nodegraph --input "$graphs/$name.graph" --output "$output/$name" --seed "$seed" \
        --preview "${build[@]}" "$@"
    local generation preview
    IFS=$'\t' read -r generation preview < <(sed -n '2p' "$output/$name/preview-timing.tsv")
    printf '%s\t%s\t%s\n' "$name" "$generation" "$preview" >> "$output/timings.tsv"
}

generate characters/head --depth 4 --views
generate characters/limb --depth 5 --views
generate models/coin --depth 4
generate models/gravity-cube --depth 5 --frames 3
generate vegetation/tree --depth 5 --views
generate vegetation/flower --depth 5 --views
generate textures/frame --depth 6
generate textures/noise --depth 5
generate flow/texture-branches --layout-only
for sound in organ chord square tremolo vibrato bell; do
    generate "sounds/$sound"
done

source_model="$output/characters/head/seed-$seed.zvox"
detail_model="$output/models/coin/seed-$seed.zvox"
generate wfc/wfc --depth 4 --bind "source=$source_model"
generate wfc/wfc2 --depth 4 --bind "source=$source_model" --bind "detail=$detail_model" \
    --bind "guide=$graphs/wfc/box-guide.graph"

printf 'Example previews and timings are in %s\n' "$output"
