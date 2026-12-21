#!/usr/bin/env bash
# Focused CLI check. Run separately from the module suites.
set -euo pipefail

mkdir -p tst/nodegraph
work=$(mktemp -d tst/nodegraph/check.XXXXXXXX)
tool=(bash bsh/tool.sh nodegraph)

"${tool[@]}" --schema --output "$work/schema" "$@"
rg -q '"nodes":\[' "$work/schema/schema.json"
"${tool[@]}" --template coin --depth 6 --seeds 2 --snapshots --nobuild --output "$work/first"
"${tool[@]}" --input "$work/first/resolved.graph" --depth 6 --seeds 2 --snapshots --nobuild --output "$work/replay"
for seed in 666 667; do
    cmp "$work/first/seed-$seed.zvox" "$work/replay/seed-$seed.zvox"
    cmp "$work/first/seed-$seed.png" "$work/replay/seed-$seed.png"
    cmp "$work/first/seed-$seed.vox" "$work/replay/seed-$seed.vox"
    cmp "$work/first/seed-$seed.vox" "$work/first/seed-$seed-step-05.vox"
    cmp "$work/first/seed-$seed.zvox" "$work/first/seed-$seed-step-05.zvox"
done
cmp "$work/first/comparison.png" "$work/replay/comparison.png"
if cmp -s "$work/first/seed-666-step-01.zvox" "$work/first/seed-666-step-03.zvox"; then
    echo 'Fill step did not change the snapshot' >&2
    exit 1
fi

"${tool[@]}" --input "$work/first/resolved.graph" --depth 6 --set node:2:Color=120,24,40,255 \
    --nobuild --output "$work/edit"
if cmp -s "$work/first/seed-666.png" "$work/edit/seed-666.png"; then
    echo 'Color edit did not change the rendered model' >&2
    exit 1
fi

if "${tool[@]}" --template coin --depth 8 --nobuild >"$work/invalid-depth.log" 2>&1; then
    echo 'Invalid depth was accepted' >&2
    exit 1
fi
if "${tool[@]}" --template wfc2 --nobuild --output "$work/missing" >"$work/missing.log" 2>&1; then
    echo 'Missing WFC2 sources were accepted' >&2
    exit 1
fi
rg -q 'PinSource' "$work/missing.log"
if "${tool[@]}" --template wfc2 --bind guide="$work/first/seed-666.zvox" \
    --nobuild --output "$work/wrong-guide" >"$work/wrong-guide.log" 2>&1; then
    echo 'Voxel model accepted on a shape pin' >&2
    exit 1
fi
rg -q 'requires a shape graph on PinShape' "$work/wrong-guide.log"
if "${tool[@]}" --template wfc2 --bind guide="$work/first/seed-666.vox" \
    --nobuild --output "$work/vox-guide" >"$work/vox-guide.log" 2>&1; then
    echo 'Voxel model accepted on a shape pin' >&2
    exit 1
fi
rg -q 'requires a shape graph on PinShape' "$work/vox-guide.log"

"${tool[@]}" --template gravity-cube --frames 3 --depth 4 --nobuild --output "$work/frames"
"${tool[@]}" --input "$work/frames/resolved.graph" --frames 3 --depth 4 --no-snapshots \
    --nobuild --output "$work/frames-replay"
for frame in 000 001 002; do
    for ext in vox png zvox; do
        cmp "$work/frames/seed-666-frame-$frame.$ext" "$work/frames-replay/seed-666-frame-$frame.$ext"
    done
    steps=("$work/frames/seed-666-frame-$frame"-step-*.vox)
    cmp "$work/frames/seed-666-frame-$frame.vox" "${steps[${#steps[@]} - 1]}"
done
if cmp -s "$work/frames/seed-666-frame-000.vox" "$work/frames/seed-666-frame-001.vox"; then
    echo 'The animated graph generated identical adjacent frames' >&2
    exit 1
fi

"${tool[@]}" --template texture-noise --depth 5 --seeds 2 --output "$work/texture" "$@"
"${tool[@]}" --input "$work/texture/resolved.graph" --depth 5 --seeds 2 \
    --nobuild --output "$work/texture-replay"
for seed in 666 667; do
    for file in "$work/texture/seed-$seed"*.png; do
        cmp "$file" "$work/texture-replay/${file##*/}"
    done
    cmp "$work/texture/seed-$seed.png" "$work/texture/seed-$seed-step-03.png"
done
if cmp -s "$work/texture/seed-666-step-01.png" "$work/texture/seed-666-step-02.png" ||
    cmp -s "$work/texture/seed-666.png" "$work/texture/seed-667.png"; then
    echo 'Texture drawing did not change pixels across steps and seeds' >&2
    exit 1
fi
"${tool[@]}" --input "$work/texture/resolved.graph" --depth 5 --set var:fill:ColorValue=180,92,40,127 \
    --no-snapshots --nobuild --output "$work/texture-edit"
if cmp -s "$work/texture/seed-666.png" "$work/texture-edit/seed-666.png"; then
    echo 'Texture variable edit did not change the pixels' >&2
    exit 1
fi
printf 'Nodegraph checks passed (%s)\n' "$work"
