#!/usr/bin/env bash
# 12 seeds' continents, a pixel block a region (the game's --continent-sheet, src/continents/dbg/sheet.c)
#   bash bsh/tool.sh continents [<seed>] [--out <folder>] [--nobuild]
#   - out/continents/<seed>_continent_sheet.png: each seed's land, and beside it the uplift, closing orange and parting
#     blue, with its plates and the way each drifts (white land, blue sea)
#   - out/continents/<seed>_continent_world.png: the first seed's 35 round its middle, joined where they join
set -uo pipefail
cd "$(dirname "$0")/../.."
source bsh/devops/pictures.sh
pictures_begin out/continents "$@"
pictures_run continents --continent-sheet "${shots}"
