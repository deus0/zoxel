#!/usr/bin/env bash
# A test's recording made a video in out/tests/, to look at (bsh/tst.sh --record)
#   bash bsh/tests/record.sh <gif> <test name>
#   out/tests/<name>_<date>_<time>.mp4, by ffmpeg, else (not installed) the gif itself; the gif given is taken
#   only the last 10 recordings are kept, anything else in the folder is left alone
set -uo pipefail
gif="$1"
name="$2"
keep=10
folder="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)/out/tests"
mkdir -p "${folder}"
video="${folder}/${name}_$(date +%Y%m%d_%H%M%S).mp4"

made=0
if command -v ffmpeg > /dev/null; then
    # an even size, h264 takes no other
    #   -min_delay 1: 60 frames a second are 1 and 2 hundredths each in a gif, it reads 1 as 10 without
    ffmpeg -v error -y -min_delay 1 -i "${gif}" -r "${zox_tst_record_fps:-60}" -vf "pad=ceil(iw/2)*2:ceil(ih/2)*2" -pix_fmt yuv420p -movflags +faststart "${video}" < /dev/null && made=1
fi
if [[ ${made} == "1" && -s "${video}" ]]; then
    rm -f "${gif}"
else
    rm -f "${video}"
    video="${video%.mp4}.gif"
    echo "!! no mp4 made, kept as a gif"
    mv "${gif}" "${video}" || exit 1
fi
echo "+ ${video}"

# the oldest past the last few, only files named as these are: their time's in their name
find "${folder}" -maxdepth 1 -type f -regextype posix-extended -regex '.*_[0-9]{8}_[0-9]{6}\.(mp4|gif)' |
    sed -E 's/^(.*_([0-9]{8}_[0-9]{6})\.[a-z0-9]+)$/\2\t\1/' | sort -r | tail -n "+$((keep + 1))" | cut -f2- |
    while IFS= read -r old; do
        rm -f "${old}"
    done
