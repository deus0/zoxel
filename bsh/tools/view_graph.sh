#!/usr/bin/env bash
# Captures one of zoxel's realm graphs in the editor's nodegraph window, to tst/graph_view/graph_view.bmp
#   bash bsh/tool.sh view_graph [--nobuild]   (the biggest graph; zox_tst_graph=<graph name> for another, i.e. head)
set -euo pipefail
cd "$(dirname "$0")/../.."
bash bsh/tst.sh graph_view "$@"
echo "> Screenshot [tst/graph_view/graph_view.bmp]"
