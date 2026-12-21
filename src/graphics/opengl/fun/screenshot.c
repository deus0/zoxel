// The frame being drawn (the back buffer) as rgb pixels, top row first, free it after; NULL if it can't
//  - call before the buffer swap, after everything is drawn
//  - size: the window's, the whole screen whichever viewport was drawn last (split screen, viewport cameras)
//  - read by screenshots (below) and the gif recorder (graphics/fun/gif.c)
static inline byte* zox_gpu_read_screen(int2 size) {
    if (size.x <= 0 || size.y <= 0) {
        return NULL;
    }
    byte* rgba = malloc((size_t) size.x * size.y * 4);
    byte* rgb = malloc((size_t) size.x * size.y * 3);
    if (!rgba || !rgb) {
        free(rgba);
        free(rgb);
        return NULL;
    }
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, size.x, size.y, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
    // gl rows start at the bottom
    for (int y = 0; y < size.y; y++) {
        const byte* from = &rgba[(size_t) (size.y - 1 - y) * size.x * 4];
        byte* to = &rgb[(size_t) y * size.x * 3];
        for (int x = 0; x < size.x; x++) {
            to[x * 3] = from[x * 4];
            to[x * 3 + 1] = from[x * 4 + 1];
            to[x * 3 + 2] = from[x * 4 + 2];
        }
    }
    free(rgba);
    return rgb;
}

// a frame read later (vulkan's reads don't wait, graphics/vulkan/fun/screen_reads.c): gl's is read now, waiting, and
//  held till taken
byte* zox_gl_screen_read = NULL;
int2 zox_gl_screen_read_size;
double zox_gl_screen_read_time;

static inline byte zox_gpu_read_screen_begin(int2 size, double time) {
    if (zox_gl_screen_read) {
        return 0;
    }
    zox_gl_screen_read = zox_gpu_read_screen(size);
    zox_gl_screen_read_size = size;
    zox_gl_screen_read_time = time;
    return zox_gl_screen_read != NULL;
}

static inline byte* zox_gpu_read_screen_end(int2* size, double* time, byte wait) {
    (void) wait;
    byte* rgb = zox_gl_screen_read;
    zox_gl_screen_read = NULL;
    *size = zox_gl_screen_read_size;
    *time = zox_gl_screen_read_time;
    return rgb;
}
