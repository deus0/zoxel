#!/usr/bin/env bash
# Exercise offscreen capture through the CLI, including the editor's fit checks.
set -euo pipefail
cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.."
mkdir -p tst/nodegraph
work=$(mktemp -d "$PWD/tst/nodegraph/preview.XXXXXXXX")
tool=(bash bsh/tool.sh nodegraph)

"${tool[@]}" --template coin --depth 4 --seed 21 --preview --output "$work/model" "$@"
"${tool[@]}" --template texture-noise --depth 5 --seed 42 --preview --set var:fill:ColorValue=100,140,160,255 \
    --output "$work/texture" "$@"
"${tool[@]}" --input "$work/texture/resolved.graph" --depth 5 --seed 43 --preview \
    --no-snapshots --nobuild --output "$work/replay"
"${tool[@]}" --template gravity-cube --depth 4 --preview --nobuild --output "$work/large"
"${tool[@]}" --template shape-box --depth 4 --nobuild --output "$work/guide"
"${tool[@]}" --template wfc2 --depth 4 --seed 42 --preview --no-snapshots --nobuild \
    --bind "source=$work/model/seed-21.vox" --bind "detail=$work/model/seed-21.vox" \
    --bind "guide=$work/guide/resolved.graph" --output "$work/bound"
for folder in model texture replay large bound; do
    [[ -s "$work/$folder/nodegraph.png" ]]
    rg -q '\[nodegraph_capture\] PASSED' "$work/$folder/preview.log"
done
if cmp -s "$work/texture/nodegraph.png" "$work/replay/nodegraph.png" ||
    cmp -s "$work/texture/seed-42.png" "$work/replay/seed-43.png"; then
    printf 'Changing the texture seed did not change both exports\n' >&2
    exit 1
fi
printf 'Nodegraph preview checks passed (%s)\n' "$work"
