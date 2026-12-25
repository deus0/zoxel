#!/usr/bin/env bash
# A realm's songs in the music editor: pictures of its piano roll and a summary (the game's --view-music,
#   src/editor/dbg/music_view.c)
#   bash bsh/tool.sh view_music [<seed>] [--out <folder>] [--nobuild]
#   - its overworld's stopped, then playing part way, its towns' zoomed out: <folder>/<seed>_<picture>.png
#     (out/music, seed 1)
set -uo pipefail
cd "$(dirname "$0")/../.."
source bsh/devops/pictures.sh
pictures_begin out/music "$@"
pictures_run music --view-music "${seed}" --view-music-out "${shots}"
