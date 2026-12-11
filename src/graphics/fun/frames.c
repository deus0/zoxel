// Frames: records the next frames drawn, every one, in memory, i.e. tests looking for a flicker
//  - zox_frames_record(count) arms it: the frame being drawn is its first, taken at its end (app_gpu_end_system, before
//    the swap, as zox_gif_capture), then each after till it has count; arm it a frame before the change (once it has
//    one), the first is how it was
//  - zox_frames_flash finds what flashed: pixels the first and last frames agree on that a frame between strays from,
//    whatever its colour (a render camera's grey clear on the screen read as 119, not white); what opens, moves or
//    fades in differs in the last frame, so isn't one
//  - zox_frames_save writes them as pngs to look at, zox_frames_clear frees them
//  - screenshots were one frame, a frame after the change at best: render textures' flash at the bottom left as their
//    ui spawned lasted its first two frames (tst render_frame_flash)
#define zox_frames_max 64

typedef struct {
    byte* frames[zox_frames_max];   // rgb, top row first
    int2 size;
    int count;      // taken
    int wanted;
} zox_frame_recorder;
zox_frame_recorder zox_frames;

typedef struct {
    int frame;      // the frame with the most, -1 none
    int pixels;     // its stray pixels
    int4 box;       // their bounds: x, y (from the top), x2, y2
} zox_frames_flashed;

void zox_frames_clear() {
    for (int i = 0; i < zox_frames.count; i++) {
        free(zox_frames.frames[i]);
        zox_frames.frames[i] = NULL;
    }
    zox_frames.count = 0;
    zox_frames.wanted = 0;
}

void zox_frames_record(int count) {
    zox_frames_clear();
    zox_frames.wanted = int_min(count, zox_frames_max);
}

byte zox_frames_recording() {
    return zox_frames.count < zox_frames.wanted;
}

// takes the frame if it's recording, before the buffer swap; size: the window's (a resize stops it)
void zox_frames_capture(int2 size) {
    if (!zox_frames_recording()) {
        return;
    }
    if (zox_frames.count && (size.x != zox_frames.size.x || size.y != zox_frames.size.y)) {
        zox_frames.wanted = zox_frames.count;
        return;
    }
    byte* pixels = zox_gpu_read_screen(size);
    if (!pixels) {
        zox_frames.wanted = zox_frames.count;
        return;
    }
    zox_frames.size = size;
    zox_frames.frames[zox_frames.count++] = pixels;
}

static inline int zox_frames_difference(const byte* a, const byte* b) {
    return abs(a[0] - b[0]) + abs(a[1] - b[1]) + abs(a[2] - b[2]);
}

// what flashed: a pixel the first and last frames agree on (within settled) that a frame between strays from (by over
//  strayed, its three channels' differences summed)
zox_frames_flashed zox_frames_flash(int settled, int strayed) {
    zox_frames_flashed flashed = { .frame = -1 };
    const int last = zox_frames.count - 1;
    if (last < 2) {
        return flashed;
    }
    const int2 size = zox_frames.size;
    for (int f = 1; f < last; f++) {
        int pixels = 0;
        int4 box = { size.x, size.y, -1, -1 };
        for (int i = 0; i < size.x * size.y; i++) {
            const byte* first = &zox_frames.frames[0][i * 3];
            const byte* end = &zox_frames.frames[last][i * 3];
            const byte* now = &zox_frames.frames[f][i * 3];
            if (zox_frames_difference(first, end) > settled || zox_frames_difference(now, first) <= strayed ||
                zox_frames_difference(now, end) <= strayed) {
                continue;
            }
            const int x = i % size.x, y = i / size.x;
            pixels++;
            box = (int4) { int_min(box.x, x), int_min(box.y, y), int_max(box.z, x), int_max(box.w, y) };
        }
        if (pixels > flashed.pixels) {
            flashed = (zox_frames_flashed) { .frame = f, .pixels = pixels, .box = box };
        }
    }
    return flashed;
}

// each frame as [prefix]_[index].png
void zox_frames_save(const char* prefix) {
    char path[512];
    for (int i = 0; i < zox_frames.count; i++) {
        snprintf(path, sizeof(path), "%s_%02i.png", prefix, i);
        zox_save_png(path, zox_frames.frames[i], zox_frames.size.x, zox_frames.size.y);
    }
}
