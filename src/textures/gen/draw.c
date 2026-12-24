// a texture node's drawing (sys/draw.c): over a region, a shape's pixels (shape2_depth) from inset deep, width deep
//  - a region of no shape: the whole texture as a box
//  - seeded: the same seed draws the same pixels, a process's own (no shared random state)
typedef struct {
    int2 size;
    int* depth;     // each pixel's depth in its shape
    int inset;      // from this deep
    int width;      // this many deep
} TextureRegion;

static inline byte texture_region_has(const TextureRegion* region, int index) {
    const int d = region->depth[index];
    return d >= region->inset && d < region->inset + region->width;
}

static inline color texture_shade(color c, float shade) {
    return (color) {
        (byte) fminf(255, c.r * shade),
        (byte) fminf(255, c.g * shade),
        (byte) fminf(255, c.b * shade),
        c.a };
}

static inline uint texture_noise_hash(int seed, int x, int y, int channel) {
    uint h = (uint) seed * 0x9E3779B1u ^ (uint) x * 0x85EBCA77u ^ (uint) y * 0xC2B2AE3Du ^ (uint) channel * 0x27D4EB2Fu;
    h ^= h >> 15;
    h *= 0x2C1B3C6Du;
    h ^= h >> 12;
    h *= 0x297A2D39u;
    return h ^ (h >> 15);
}

// its region color c
void draw_texture_fill_region(color* data, const TextureRegion* region, color c) {
    const int2 size = region->size;
    for (int y = 0; y < size.y; y++) {
        for (int x = 0; x < size.x; x++) {
            const int index = y * size.x + x;
            if (texture_region_has(region, index)) {
                data[index] = c;
            }
        }
    }
}

// its region shaded lighter at its top (row 0) and darker at its bottom by gradient
void draw_texture_gradient(color* data, const TextureRegion* region, float gradient) {
    const int2 size = region->size;
    for (int y = 0; y < size.y; y++) {
        const float t = size.y > 1 ? (float) y / (size.y - 1) : 0;
        for (int x = 0; x < size.x; x++) {
            const int index = y * size.x + x;
            if (texture_region_has(region, index)) {
                data[index] = texture_shade(data[index], 1 + gradient * (1 - 2 * t));
            }
        }
    }
}

// its region under c, as much of it as its alpha (255 all, 128 half)
void draw_texture_border(color* data, const TextureRegion* region, color c) {
    const int length = region->size.x * region->size.y;
    const int under = c.a == 255 ? 0 : 256 - c.a;
    for (int i = 0; i < length; i++) {
        if (texture_region_has(region, i)) {
            data[i].r = (data[i].r * under + c.r * (256 - under)) / 256;
            data[i].g = (data[i].g * under + c.g * (256 - under)) / 256;
            data[i].b = (data[i].b * under + c.b * (256 - under)) / 256;
        }
    }
}

// its region's first ring (inset deep) raised: lighter where its outside is above or left of it, else darker
void draw_texture_bevel(color* data, const TextureRegion* region, float light, float dark) {
    const int2 size = region->size;
    for (int y = 0; y < size.y; y++) {
        for (int x = 0; x < size.x; x++) {
            const int index = y * size.x + x;
            const int d = region->depth[index];
            if (d != region->inset || !texture_region_has(region, index)) {
                continue;
            }
            const byte lit = x == 0 || y == 0 || region->depth[index - 1] < d || region->depth[index - size.x] < d;
            data[index] = texture_shade(data[index], lit ? light : dark);
        }
    }
}

// its region's pixels brightened by up to amount a channel, by seed
void draw_texture_noise(color* data, const TextureRegion* region, int amount, int seed) {
    if (amount <= 0) {
        return;
    }
    const int2 size = region->size;
    for (int y = 0; y < size.y; y++) {
        for (int x = 0; x < size.x; x++) {
            const int index = y * size.x + x;
            if (!texture_region_has(region, index)) {
                continue;
            }
            color* c = &data[index];
            c->r = int_min(255, c->r + texture_noise_hash(seed, x, y, 0) % amount);
            c->g = int_min(255, c->g + texture_noise_hash(seed, x, y, 1) % amount);
            c->b = int_min(255, c->b + texture_noise_hash(seed, x, y, 2) % amount);
        }
    }
}

// each pixel's channels varied up to amount either side of its own (clamped), by seed
void draw_texture_vary(color* data, int2 size, int amount, int seed) {
    zox_srand(seed);
    for (int x = 0; x < size.x; x++) {
        for (int y = 0; y < size.y; y++) {
            color* c = &data[x + y * size.x];
            byte* channels[3] = { &c->r, &c->g, &c->b };
            for (int i = 0; i < 3; i++) {
                const int low = int_max(*channels[i] - amount, 0), high = int_min(*channels[i] + amount, 255);
                *channels[i] = low + (high != low ? zox_rand() % (high - low) : 0);
            }
        }
    }
}

// a drawn shape's edge: its fill pixels within thickness of a pixel that isn't (or the texture's side) become outline
void draw_texture_outline(color* data, int2 size, color fill, color outline, byte thickness) {
    const int count = size.x * size.y;
    color* source = malloc(sizeof(color) * count);
    if (!source) {
        return;
    }
    memcpy(source, data, sizeof(color) * count);
    for (int y = 0; y < size.y; y++) {
        for (int x = 0; x < size.x; x++) {
            const int index = y * size.x + x;
            if (!color_equal(source[index], fill)) {
                continue;
            }
            byte border = 0;
            for (int oy = -(int) thickness; oy <= (int) thickness && !border; oy++) {
                for (int ox = -(int) thickness; ox <= (int) thickness; ox++) {
                    const int nx = x + ox, ny = y + oy;
                    if (nx < 0 || ny < 0 || nx >= size.x || ny >= size.y || !color_equal(source[ny * size.x + nx], fill)) {
                        border = 1;
                        break;
                    }
                }
            }
            if (border) {
                data[index] = outline;
            }
        }
    }
    free(source);
}
