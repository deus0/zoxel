#!/usr/bin/env bash
# Focused CLI check. Run separately from the module suites.
set -euo pipefail

mkdir -p tst/nodegraph
work=$(mktemp -d tst/nodegraph/check.XXXXXXXX)
tool=(bash bsh/tool.sh nodegraph)

"${tool[@]}" --schema --output "$work/schema" "$@"
python3 -m json.tool "$work/schema/schema.json" >/dev/null
"${tool[@]}" --template coin --depth 6 --seeds 2 --snapshots --nobuild --output "$work/first"
"${tool[@]}" --input "$work/first/resolved.graph" --depth 6 --seeds 2 --snapshots --nobuild --output "$work/replay"
for seed in 666 667; do
    cmp "$work/first/seed-$seed.zvox" "$work/replay/seed-$seed.zvox"
    cmp "$work/first/seed-$seed.png" "$work/replay/seed-$seed.png"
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
printf 'Nodegraph checks passed (%s)\n' "$work"
