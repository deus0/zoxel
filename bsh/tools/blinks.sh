#!/usr/bin/env bash
# Blinks in a recording held still (bash bsh/tst.sh xr_still, or a flyby with zox_tst_flyby_hold): a pixel that
#   changes for one frame and comes back (the frames either side alike, this one far from them); with nothing moving
#   that's flicker, whatever its colour; counted in each frame by a script, not looked at
#   bash bsh/tools/blinks.sh [tst/xr_still.gif]   a gif or a video
#   zox_blinks_change=48 ...   how far a channel of 255 moves to count (48 by default); its neighbours alike within a third
#   prints the frames with blinks (frame: pixels), the total, and saves the worst as <its folder>/blinks_worst.png
#   (before, the blink's frame with its blinks magenta, after); exits 1 if any frame blinks
set -uo pipefail
cd "$(dirname "$0")/../.."
input=${1:-tst/xr_still.gif}
[[ -f "$input" ]] || { echo "no [$input]"; exit 2; }
size=$(ffprobe -v error -select_streams v:0 -show_entries stream=width,height -of csv=p=0 "$input")
read -r -d '' count <<'P'
import sys, numpy as np
w, h, change, worst_path = int(sys.argv[1]), int(sys.argv[2]), int(sys.argv[3]), sys.argv[4]
data = np.frombuffer(sys.stdin.buffer.read(), dtype=np.uint8)
frames = data[: data.size // (w * h * 3) * w * h * 3].reshape(-1, h, w, 3).astype(np.int16)
def blinks(i):
    away = np.abs(frames[i] - frames[i - 1]).max(axis=2) >= change
    back = np.abs(frames[i + 1] - frames[i - 1]).max(axis=2) < change // 3
    return away & back
total, with_blinks, worst, worst_i = 0, 0, 0, -1
for i in range(1, len(frames) - 1):
    n = int(blinks(i).sum())
    if n:
        print(f"frame {i}: {n}")
        total += n
        with_blinks += 1
        if n > worst:
            worst, worst_i = n, i
print(f"blinks: [{total}] pixels in [{with_blinks}] of [{len(frames)}] frames, most [{worst}] (frame {worst_i})")
if worst_i >= 0:
    mid = frames[worst_i].copy()
    mid[blinks(worst_i)] = (255, 0, 255)
    strip = np.concatenate([frames[worst_i - 1], mid, frames[worst_i + 1]], axis=1).astype(np.uint8)
    with open(worst_path, "wb") as f:
        f.write(f"P6 {strip.shape[1]} {strip.shape[0]} 255\n".encode())
        f.write(strip.tobytes())
sys.exit(1 if total else 0)
P
ppm="$(dirname "$input")/blinks_worst.ppm"
ffmpeg -loglevel error -i "$input" -fps_mode passthrough -f rawvideo -pix_fmt rgb24 - |
    python3 -I -c "$count" "${size%,*}" "${size#*,}" "${zox_blinks_change:-48}" "$ppm"
code=${PIPESTATUS[1]}
if [[ -f "$ppm" ]]; then
    magick "$ppm" "${ppm%.ppm}.png" && rm "$ppm" && echo "worst: ${ppm%.ppm}.png"
fi
exit "$code"
