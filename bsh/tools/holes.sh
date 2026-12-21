#!/usr/bin/env bash
# Holes in a recording of the land (bash bsh/tools/flyby.sh: its background magenta, a colour no land is): a pixel
#   magenta for one frame, with none near it the frames either side, is a face missing for a frame inside the land (the
#   steady background past the land's edge, and that edge streaming in and out, aren't counted); counted in each
#   frame by a script, not looked at
#   bash bsh/tools/holes.sh [tst/flyby/voxel_terrains/lod_flyby/flyby.gif]   a gif or a video
#   zox_holes_fuzz=40 ...      how near magenta counts, per channel of 255 (40 by default)
#   zox_holes_near=6 ...       pixels round a hole the frames either side have no background in (6 by default)
#   prints the frames with holes (frame: pixels), the total, and saves the worst as <its folder>/holes_worst.png
#   (before, the hole's frame with its holes white, after); exits 1 if any frame has holes
#   also inside: magenta not joined to the background at the frame's top (past the land), however long it stays (a
#   chunk missing for many frames); a chunk fading in at the land's edge shows some, dithered
set -uo pipefail
cd "$(dirname "$0")/../.."
input=${1:-tst/flyby/voxel_terrains/lod_flyby/flyby.gif}
[[ -f "$input" ]] || { echo "no [$input]"; exit 2; }
size=$(ffprobe -v error -select_streams v:0 -show_entries stream=width,height -of csv=p=0 "$input")
read -r -d '' count <<'P'
import sys, numpy as np
w, h, fuzz, worst_path, near = int(sys.argv[1]), int(sys.argv[2]), int(sys.argv[3]), sys.argv[4], int(sys.argv[5])
data = np.frombuffer(sys.stdin.buffer.read(), dtype=np.uint8)
frames = data[: data.size // (w * h * 3) * w * h * 3].reshape(-1, h, w, 3).astype(np.int16)
magenta = (np.abs(frames[..., 0] - 255) < fuzz) & (frames[..., 1] < fuzz) & (np.abs(frames[..., 2] - 255) < fuzz)
# each frame's background grown by near pixels: a hole beside it the frame before or after is the land's edge moving
def grow(mask):
    out = mask.copy()
    for _ in range(near):
        g = out.copy()
        g[1:] |= out[:-1]; g[:-1] |= out[1:]; g[:, 1:] |= out[:, :-1]; g[:, :-1] |= out[:, 1:]
        out = g
    return out
grown = [grow(m) for m in magenta]
def holes(i):
    return magenta[i] & ~grown[i - 1] & ~grown[i + 1]
# magenta joined to the top row's (the background past the land's edge), grown through magenta till it stops
def outside(mask):
    out = np.zeros_like(mask)
    out[0] = mask[0]
    while True:
        g = out.copy()
        g[1:] |= out[:-1]; g[:-1] |= out[1:]; g[:, 1:] |= out[:, :-1]; g[:, :-1] |= out[:, 1:]
        g &= mask
        if (g == out).all():
            return out
        out = g
inside = [int((m & ~outside(m)).sum()) for m in magenta]
inside_frames = sum(1 for n in inside if n)
print(f"inside: [{sum(inside)}] pixels in [{inside_frames}] of [{len(frames)}] frames, most [{max(inside) if inside else 0}]")
total, with_holes, worst, worst_i = 0, 0, 0, -1
for i in range(1, len(frames) - 1):
    hole = holes(i)
    n = int(hole.sum())
    if n:
        print(f"frame {i}: {n}")
        total += n
        with_holes += 1
        if n > worst:
            worst, worst_i = n, i
print(f"holes: [{total}] pixels in [{with_holes}] of [{len(frames)}] frames, most [{worst}]")
if worst_i >= 0:
    mid = frames[worst_i].copy()
    mid[holes(worst_i)] = 255
    strip = np.concatenate([frames[worst_i - 1], mid, frames[worst_i + 1]], axis=1).astype(np.uint8)
    with open(worst_path, "wb") as f:
        f.write(f"P6 {strip.shape[1]} {strip.shape[0]} 255\n".encode())
        f.write(strip.tobytes())
sys.exit(1 if total else 0)
P
ffmpeg -loglevel error -i "$input" -fps_mode passthrough -f rawvideo -pix_fmt rgb24 - |
    python3 -I -c "$count" "${size%,*}" "${size#*,}" "${zox_holes_fuzz:-40}" "$(dirname "$input")/holes_worst.ppm" "${zox_holes_near:-6}"
code=${PIPESTATUS[1]}
ppm="$(dirname "$input")/holes_worst.ppm"
if [[ -f "$ppm" ]]; then
    magick "$ppm" "${ppm%.ppm}.png" && rm "$ppm" && echo "worst: ${ppm%.ppm}.png"
fi
exit "$code"
