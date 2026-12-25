#!/usr/bin/env bash
# Which towns a world's portals join, a map from its seed (the game's --portals-map, src/towns/dbg/portals_map.c)
#   bash bsh/tool.sh portals [<seed>] [--out <folder>] [--nobuild]
#   - out/portals/<seed>_portals_map.png: a dot a town, bigger a city, the two a pair joins in the same colour, grey for
#     one with none
#   - out/portals/<seed>_portals_links.png: the same with a line from each to the other
#   - 96 x 96 regions round the middle, over the land; the faint grid is the squares towns are paired by
set -uo pipefail
cd "$(dirname "$0")/../.."
source bsh/devops/pictures.sh
pictures_begin out/portals "$@"
pictures_run portals --portals-map "${shots}"
