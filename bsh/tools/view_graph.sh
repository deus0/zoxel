#!/usr/bin/env bash
# A look at one of zoxel's realm graphs in the editor's nodegraph window (the game's --graph-view,
#   src/editor/dbg/graph_view.c)
#   bash bsh/tool.sh view_graph [<graph>] [--out <folder>] [--nobuild]
#   - a realm of seed 666, its biggest graph or the named one (head, clothes, gravity cube, sound_organ):
#     out/graph_view/1_graph_view.png
set -uo pipefail
cd "$(dirname "$0")/../.."
graph=biggest
[[ $# -gt 0 && $1 != --* ]] && graph=$1 && shift
source bsh/devops/pictures.sh
pictures_begin out/graph_view "$@"
pictures_run graph --graph-view "${graph}" --graph-view-out "${shots}"
