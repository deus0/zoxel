#!/usr/bin/env bash
# Realms' colour themes as a grid, 12 from a seed on (the game's --color-themes, src/colors/dbg/themes_view.c)
#   bash bsh/tool.sh color_themes [<seed>] [--out <folder>] [--nobuild]
#   - a row a seed, a block a harmony, dark mid light down, muted vivid across: out/color_themes/<seed>_color_themes.png
set -uo pipefail
cd "$(dirname "$0")/../.."
source bsh/devops/pictures.sh
pictures_begin out/color_themes "$@"
pictures_run colors --color-themes "${seed}" --color-themes-out "${shots}"
