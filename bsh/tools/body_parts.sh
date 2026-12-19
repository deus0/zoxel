#!/usr/bin/env bash
set -uo pipefail

zox_tst_settings= zox_tst_seed="${zox_tst_seed:-666}" bash bsh/tools/body.sh "$@"
code=$?
if [[ -f tst/body_views/body_views.bmp && -f tst/body_views/parts_actual.bmp ]]; then
    magick tst/body_views/body_views.png -crop 230x230+0+0 +repage -resize 460x460 tst/body_views/body_front.png
    magick montage tst/body_views/body_front.png tst/body_views/parts_actual.png \
        -tile 2x1 -geometry 460x460+4+4 tst/body_views/body_parts_compare.png
    echo "> tst/body_views/body_parts_compare.png"
    if [[ -f tst/body_views/parts_hand_removed.png ]]; then
        magick montage tst/body_views/body_front.png tst/body_views/parts_actual.png \
            tst/body_views/parts_hand_removed.png -tile 3x1 -geometry 460x460+4+4 tst/body_views/body_parts_rebuild.png
        echo "> tst/body_views/body_parts_rebuild.png"
    fi
fi
exit "$code"
