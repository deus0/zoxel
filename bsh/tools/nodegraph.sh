#!/usr/bin/env bash
# Run a model nodegraph in the isolated Models module
set -euo pipefail

usage() {
    cat <<'HELP'
Usage: bash bsh/tool.sh nodegraph (--input FILE | --template NAME | --schema) [options]
  --template NAME Start from the coin, wfc2 or shape-box template
  --output DIR    Destination directory (default: a new tst/nodegraph run)
  --seed N        Starting seed (default: 666)
  --seeds N       Number of consecutive seeds (default: 1)
  --depth N       Octree depth, 1–7 (default: 5)
  --snapshots     Export intermediate node outputs
  --views         Export additional model views
  --metrics       Print generation metrics as well as writing them
  --set TARGET=V  Edit node:STEP:PROPERTY or var:NAME:PROPERTY
  --bind NAME=FILE Bind a graph variable to a .vox, .zvox or Shape3 .graph
  --schema        Write and print the supported nodes, properties and pins
  --nobuild       Require the existing isolated Models binary
  --build         Refresh the isolated Models binary
  --help          Print this help
HELP
}
input= template= output= seed=666 seeds=1 depth=5 snapshots=0 views=0 metrics=0 schema=0 build=auto
edits=()
while (($#)); do
    case "$1" in
        --help|-h) usage; exit 0 ;;
        --input|--template|--output|--seed|--seeds|--depth)
            if (($# < 2)) || [[ "$2" == --* || "$2" == *$'\n'* || "$2" == *$'\r'* ]]; then
                printf 'Missing or invalid value for %s\n' "$1" >&2
                exit 2
            fi
            case "$1" in
                --input) input="$2" ;;
                --template) template="$2" ;;
                --output) output="$2" ;;
                --seed) seed="$2" ;;
                --seeds) seeds="$2" ;;
                --depth) depth="$2" ;;
            esac
            shift 2 ;;
        --set|--bind)
            if (($# < 2)) || [[ "$2" != *=* || "$2" == *$'
'* || "$2" == *$''* ]]; then
                printf 'Expected TARGET=VALUE for %s\n' "$1" >&2
                exit 2
            fi
            if [[ "$1" == --bind ]]; then
                asset="${2#*=}"
                if [[ ! -f "$asset" ]]; then printf 'Asset is missing: %s\n' "$asset" >&2; exit 2; fi
                edits+=("bind ${2%%=*}=$(realpath -- "$asset")")
            else
                edits+=("set $2")
            fi
            shift 2 ;;
        --schema) schema=1; shift ;;
        --snapshots) snapshots=1; shift ;;
        --views) views=1; shift ;;
        --metrics) metrics=1; shift ;;
        --nobuild) build=no; shift ;;
        --build) build=yes; shift ;;
        *) printf 'Unknown nodegraph option: %s\n' "$1" >&2; exit 2 ;;
    esac
done
if ((schema)); then
    input=-
elif [[ -n "$template" && -z "$input" && "$template" =~ ^(coin|wfc2|shape-box)$ ]]; then
    input="template:$template"
elif [[ -z "$template" && -f "$input" ]]; then
    input=$(realpath -- "$input")
else
    printf 'Supply an existing graph with --input FILE or choose a supported --template\n' >&2
    exit 2
fi
if [[ ! "$seed" =~ ^[0-9]+$ || ! "$seeds" =~ ^[1-9][0-9]*$ || ! "$depth" =~ ^[1-7]$ ]]; then
    printf 'Expected a nonnegative seed, positive seed count and depth 1–7\n' >&2
    exit 2
fi
mkdir -p tst/nodegraph
if [[ -z "$output" ]]; then
    output=$(mktemp -d "$PWD/tst/nodegraph/run.XXXXXXXX")
else
    mkdir -p -- "$output"
    output=$(realpath -- "$output")
fi
exec {output_lock}>"$output/.nodegraph.lock"
if ! flock -n "$output_lock"; then
    printf 'A nodegraph run already owns %s\n' "$output" >&2
    exit 2
fi
binary="$PWD/bin/nodegraph_models/nodegraph_models.bin"
exec {build_lock}>tst/nodegraph/build.lock
if [[ "$build" == yes || ( "$build" == auto && ! -x "$binary" ) ]]; then
    flock -x "$build_lock"
    if [[ "$build" == yes || ( "$build" == auto && ! -x "$binary" ) ]]; then
        if ! bash bsh/build.sh zoxel --module models --headless --logs --release --out nodegraph_models >"$output/build.log" 2>&1; then
            tail -30 "$output/build.log" >&2
            exit 1
        fi
    fi
fi
flock -s "$build_lock"
if [[ ! -x "$binary" ]]; then
    printf 'The isolated Models binary is missing. Run without --nobuild.\n' >&2
    exit 2
fi
request=$(mktemp /tmp/zox-nodegraph.XXXXXXXX)
trap 'unlink "$request"' EXIT
printf '%s\n' "$input" "$output" "$seed" "$seeds" "$depth" "$snapshots" "$views" >"$request"
if ((${#edits[@]})); then printf '%s\n' "${edits[@]}" >>"$request"; fi
cp -- "$request" "$output/settings.txt"
wc -c < "$binary" > "$output/binary-bytes.txt"
if (cd "$(dirname "$binary")" && "./${binary##*/}" --nodegraph-tool "$request" --nosaves) >"$output/generation.log" 2>&1; then
    printf 'Nodegraph output: %s\n' "$output"
    if ((schema)); then
        cat "$output/schema.json"
    elif ((metrics)) && [[ "$template" != shape-box ]]; then
        cat "$output/metrics.jsonl"
    fi
else
    tail -30 "$output/generation.log" >&2
    exit 1
fi
