#!/usr/bin/env bash
# Process a content nodegraph in its isolated module.
set -euo pipefail

usage() {
    cat <<'HELP'
Usage: bash bsh/tool.sh nodegraph (--input FILE | --template NAME | --schema) [options]
  --template NAME Start from coin, wfc, wfc2, shape-box, gravity-cube,
                  texture-frame, texture-noise or sound-organ
  --output DIR    Destination directory (default: out/<nodegraph_name>)
  --seed N        Starting seed (default: 666)
  --seeds N       Number of consecutive seeds (default: 1)
  --depth N       Octree depth or log2 texture size, 1–7 (default: 5)
  --frames N      Voxel animation frames per seed, 1–255 (default: 1)
  --snapshots     Export intermediate node outputs (default)
  --no-snapshots  Export final results only
  --views         Export additional model views
  --preview       Render the editor nodegraph to nodegraph.png
  --layout-only   Preview a saved graph without executing it (also supports branches)
  --metrics       Print generation metrics as well as writing them
  --set TARGET=V  Edit node:STEP:PROPERTY or var:NAME:PROPERTY
  --bind NAME=FILE Bind a graph variable to a .vox, .zvox or shape .graph
  --schema        Write and print the model nodes, properties and pins
  --nobuild       Require the existing isolated content binary
  --build         Refresh the isolated content binary
  --help          Print this help
HELP
}
input= template= output= seed=666 seeds=1 depth=5 frames=1 snapshots=1 views=0 preview=0 metrics=0 schema=0 build=auto
layout_only=0
edits=()
while (($#)); do
    case "$1" in
        --help|-h) usage; exit 0 ;;
        --input|--template|--output|--seed|--seeds|--depth|--frames)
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
                --frames) frames="$2" ;;
            esac
            shift 2 ;;
        --set|--bind)
            if (($# < 2)) || [[ "$2" != *=* || "$2" == *$'\n'* || "$2" == *$'\r'* ]]; then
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
        --no-snapshots) snapshots=0; shift ;;
        --views) views=1; shift ;;
        --preview) preview=1; shift ;;
        --layout-only) preview=1; layout_only=1; shift ;;
        --metrics) metrics=1; shift ;;
        --nobuild) build=no; shift ;;
        --build) build=yes; shift ;;
        *) printf 'Unknown nodegraph option: %s\n' "$1" >&2; exit 2 ;;
    esac
done
if ((preview)) && { ((schema)) || [[ "$template" == shape-box ]]; }; then
    printf "Preview requires a model or texture generation run\n" >&2
    exit 2
fi
if ((layout_only)) && [[ -z "$input" || -n "$template" || ${#edits[@]} -ne 0 ]]; then
    printf '%s\n' '--layout-only requires a saved graph and accepts no edits or bindings' >&2
    exit 2
fi
if ((schema)); then
    input=-
elif [[ -n "$template" && -z "$input" && "$template" =~ ^(coin|wfc|wfc2|shape-box|gravity-cube|texture-frame|texture-noise|sound-organ)$ ]]; then
    input="template:$template"
elif [[ -z "$template" && -f "$input" ]]; then
    input=$(realpath -- "$input")
else
    printf 'Supply an existing graph with --input FILE or choose a supported --template\n' >&2
    exit 2
fi
if [[ ! "$seed" =~ ^[0-9]+$ || ! "$seeds" =~ ^[1-9][0-9]*$ || ! "$depth" =~ ^[1-7]$ || ! "$frames" =~ ^[1-9][0-9]{0,2}$ || "$frames" -gt 255 ]]; then
    printf 'Expected a nonnegative seed, positive seed count, depth 1–7 and frame count 1–255\n' >&2
    exit 2
fi
repo=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.." && pwd)
if [[ -n "$output" ]]; then
    mkdir -p -- "$output"
    output=$(realpath -- "$output")
fi
cd -- "$repo"
mkdir -p tst/nodegraph
if [[ -z "$output" ]]; then
    graph_name=${template:-${input##*/}}
    graph_name=${graph_name%.graph}
    if ((schema)); then graph_name=schema; fi
    if [[ -z "$graph_name" || "$graph_name" == . || "$graph_name" == .. ]]; then graph_name=nodegraph; fi
    output="$repo/out/$graph_name"
    mkdir -p -- "$output"
fi
exec {output_lock}>"$output/.nodegraph.lock"
if ! flock -n "$output_lock"; then
    printf 'A nodegraph run already owns %s\n' "$output" >&2
    exit 2
fi
module=models
if [[ "$template" == sound-* ]]; then
    module=sounds
elif [[ "$template" == texture-* ]]; then
    module=textures
elif [[ "$input" != - && -f "$input" ]]; then
    # The saved root's content tag names its module, as in textures.TextureGraph.
    while IFS= read -r line; do
        if [[ "$line" == 'entity '* && "$line" != 'entity 0' ]]; then break; fi
        if [[ "$line" =~ ^add\ ([a-z_][a-z_0-9]*)\.([A-Z][A-Za-z0-9]*Graph)$ ]]; then
            owner=${BASH_REMATCH[1]}
            kind=${BASH_REMATCH[2]}
            if [[ "$owner" != nodes && "${kind,,}" == "${owner%s}graph" ]]; then
                module=$owner
                break
            fi
        fi
    done <"$input"
fi
if [[ "$module" != models ]] && ((frames != 1)); then
    printf "Frame sequences require a model graph\n" >&2
    exit 2
fi
launch="--$module-nodegraph-tool"
# The new request format and launch flags require a fresh binary on the first run.
build_name="nodegraph_${module}_v2"
binary="$repo/bin/$build_name/$build_name.bin"
exec {build_lock}>tst/nodegraph/build.lock
request=$(mktemp /tmp/zox-nodegraph.XXXXXXXX)
trap 'unlink "$request"' EXIT
printf '%s\n' "$input" "$output" "$seed" "$seeds" "$depth" "$snapshots" "$views" "$frames" >"$request"
if ((${#edits[@]})); then printf '%s\n' "${edits[@]}" >>"$request"; fi
cp -- "$request" "$output/settings.txt"
generation_ms=0
if ((!layout_only)); then
    if [[ "$build" == yes || ( "$build" == auto && ! -x "$binary" ) ]]; then
        flock -x "$build_lock"
        if [[ "$build" == yes || ( "$build" == auto && ! -x "$binary" ) ]]; then
            if ! bash bsh/build.sh zoxel --module "$module" --headless --logs --release --out "$build_name" >"$output/build.log" 2>&1; then
                tail -30 "$output/build.log" >&2
                exit 1
            fi
        fi
    fi
    flock -s "$build_lock"
    if [[ ! -x "$binary" ]]; then
        printf 'The isolated content binary is missing. Run without --nobuild.\n' >&2
        exit 2
    fi
    wc -c < "$binary" > "$output/binary-bytes.txt"
    generation_start=${EPOCHREALTIME/./}
    if (cd "$(dirname "$binary")" && "./${binary##*/}" "$launch" "$request" --nosaves) >"$output/generation.log" 2>&1; then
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
    generation_ms=$(( (${EPOCHREALTIME/./} - generation_start) / 1000 ))
    if [[ "$module" == sounds ]]; then
        # a step can be past full, it feeds others: drawn, only the sounds are judged
        if ((snapshots)); then bash bsh/tools/wav_check.sh --png "$output"/seed-*-step-*.wav >"$output/steps.txt" || true; fi
        for ((sound_seed = 10#$seed; sound_seed < 10#$seed + seeds; sound_seed++)); do
            bash bsh/tools/wav_check.sh --png "$output/seed-$sound_seed.wav"
        done
    fi
fi

if ((preview)); then
    preview_dir=$(mktemp -d /tmp/zox-graph-preview.XXXXXXXX)
    trap 'unlink "$request"; [[ ! -f "$preview_dir/settings" ]] || unlink "$preview_dir/settings"; [[ ! -f "$preview_dir/graph.png" ]] || unlink "$preview_dir/graph.png"; rmdir "$preview_dir"' EXIT
    {
        if ((layout_only)); then printf '%s\n' "$input"; else printf '%s\n' "$output/resolved.graph"; fi
        tail -n +2 "$request"
    } >"$preview_dir/settings"
    editor_bin="$repo/tst/bin/tst_nodegraph_preview_opengl/tst_nodegraph_preview_opengl.bin"
    flock -x "$build_lock"
    if [[ "$build" == yes || ( "$build" == auto && ! -x "$editor_bin" ) ]]; then
        if ! zox_extra_dflags=-Dzox_tests bash bsh/build.sh --module editor --opengl --debug --logs \
            --out tst/bin/tst_nodegraph_preview_opengl >"$output/preview-build.log" 2>&1; then
            tail -30 "$output/preview-build.log" >&2
            exit 1
        fi
    fi
    flock -s "$build_lock"
    if [[ ! -x "$editor_bin" ]]; then
        printf 'The isolated Editor binary is missing. Run without --nobuild.\n' >&2
        exit 2
    fi
    egl_device=0
    capture_environment=()
    # the editor runs texture and model graphs beside their nodes, a sound's steps are its wavs
    if ((layout_only)) || [[ "$module" == sounds ]]; then capture_environment+=(zox_nodegraph_layout_only=1); fi
    if [[ "$(uname -m)" == aarch64 ]]; then egl_device=2; fi
    preview_start=${EPOCHREALTIME/./}
    if ! (cd "$(dirname "$editor_bin")" &&
        SDL_AUDIODRIVER=dummy SDL_VIDEODRIVER=offscreen SDL_HINT_EGL_DEVICE="${zox_tst_egl_device:-$egl_device}" \
        __EGL_VENDOR_LIBRARY_FILENAMES=/usr/share/glvnd/egl_vendor.d/50_mesa.json \
        LIBGL_ALWAYS_SOFTWARE=1 GALLIUM_DRIVER=llvmpipe EGL_PLATFORM=surfaceless \
        zox_nodegraph_capture_request="$preview_dir/settings" zox_nodegraph_capture_path="$preview_dir/graph.png" \
        env "${capture_environment[@]}" timeout -k 5 150 "./${editor_bin##*/}" --tst nodegraph_capture --background --gles --nosaves
    ) >"$output/preview.log" 2>&1; then
        tail -30 "$output/preview.log" >&2
        exit 1
    fi
    mv -- "$preview_dir/graph.png" "$output/nodegraph.png"
    printf 'generation_ms\tpreview_ms\n%d\t%d\n' "$generation_ms" \
        "$(( (${EPOCHREALTIME/./} - preview_start) / 1000 ))" > "$output/preview-timing.tsv"
    printf 'Nodegraph preview: %s/nodegraph.png\n' "$output"
fi
