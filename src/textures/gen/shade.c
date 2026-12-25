// a model's picture shaded by its depths (TextureDepth: 0 none of it, 1 its first voxels, one more each voxel in), as
//  pixel art is: only its own pixels, those with no depth stay as they are
//  - a texture's rows go up as it's shown (a model's y), so its top left is its last row's first pixel
#define texture_shade_light 0.45f       // the default amounts: a slope facing the light lighter by this, away darker
#define texture_shade_dark 0.5f         // a crease's darkest, closer voxels all round its step
#define texture_shade_rim 0.4f          // its silhouette's edge brighter by up to this, a third of it towards white
#define texture_shade_edge 2            // how far back its outside is taken to be, its edges sloping away
#define texture_shade_broad 0.4f        // the light's share across the whole of it, the rest its slopes'
#define texture_shade_crease 4          // a step this deep as dark as one gets, a shallow one much less (squared)

static inline byte texture_depth_at(const byte* depths, int2 size, int x, int y) {
    return x < 0 || y < 0 || x >= size.x || y >= size.y ? 0 : depths[y * size.x + x];
}

// a neighbour's depth as a slope sees it: outside is a step back
static inline int texture_depth_slope(const byte* depths, int2 size, int x, int y, int depth) {
    const int d = texture_depth_at(depths, size, x, y);
    return d ? d : depth + texture_shade_edge;
}

// 0 to 1, how much closer pixels stand over x, y: three neighbours a deep step up (a wall's foot) are all of it
static inline float texture_depth_crease(const byte* depths, int2 size, int x, int y, int depth) {
    float sum = 0;
    for (int oy = -1; oy <= 1; oy++) {
        for (int ox = -1; ox <= 1; ox++) {
            const int d = texture_depth_at(depths, size, x + ox, y + oy);
            const float step = d && d < depth ? int_min(depth - d, texture_shade_crease) / (float) texture_shade_crease : 0;
            sum += step * step;
        }
    }
    return fminf(1, sum / 3);
}

// lit from the top left by light (its slopes, and across all of it), its creases darkened by dark, its silhouette's
//  edge brightened by rim, most where it's lit
void draw_texture_shade(color* data, const byte* depths, int2 size, float light, float dark, float rim) {
    int2 low = size, high = { -1, -1 };
    for (int y = 0; y < size.y; y++) {
        for (int x = 0; x < size.x; x++) {
            if (depths[y * size.x + x]) {
                low = (int2) { int_min(low.x, x), int_min(low.y, y) };
                high = (int2) { int_max(high.x, x), int_max(high.y, y) };
            }
        }
    }
    const float across = int_max(1, high.x - low.x + high.y - low.y);
    for (int y = low.y; y <= high.y; y++) {
        for (int x = low.x; x <= high.x; x++) {
            const int index = y * size.x + x;
            const int d = depths[index];
            if (!d) {
                continue;
            }
            const int left = texture_depth_slope(depths, size, x - 1, y, d), right = texture_depth_slope(depths, size, x + 1, y, d);
            const int up = texture_depth_slope(depths, size, x, y + 1, d), down = texture_depth_slope(depths, size, x, y - 1, d);
            const float slope = clampf((left - right + up - down) * 0.25f, -1, 1);
            const float broad = 2 * (high.x - x + y - low.y) / across - 1;
            const float lit = slope * (1 - texture_shade_broad) + broad * texture_shade_broad;
            color c = texture_shade(data[index],
                fmaxf(0, 1 + light * lit) * (1 - dark * texture_depth_crease(depths, size, x, y, d)));
            const byte edge = !texture_depth_at(depths, size, x - 1, y) || !texture_depth_at(depths, size, x + 1, y) ||
                !texture_depth_at(depths, size, x, y - 1) || !texture_depth_at(depths, size, x, y + 1);
            if (edge) {
                const float bright = clampf(rim * (0.6f + 0.4f * lit), 0, 1);
                c = color_mix(color_white, texture_shade(c, 1 + bright), bright / 3);
                c.a = data[index].a;
            }
            data[index] = c;
        }
    }
}

// a ring thickness wide round a model's picture, over what's behind it (a glow)
void draw_texture_outline_depth(color* data, const byte* depths, int2 size, color outline, int thickness) {
    for (int y = 0; y < size.y; y++) {
        for (int x = 0; x < size.x; x++) {
            byte beside = 0;
            for (int oy = -thickness; oy <= thickness && !beside; oy++) {
                for (int ox = -thickness; ox <= thickness && !beside; ox++) {
                    beside = texture_depth_at(depths, size, x + ox, y + oy) != 0;
                }
            }
            if (beside && !depths[y * size.x + x]) {
                data[y * size.x + x] = outline;
            }
        }
    }
}

// a soft round glow from the middle, gone by radius of the way to its sides, as strong as its alpha: over what's drawn,
//  its own alpha where nothing is
void draw_texture_glow(color* data, int2 size, color glow, float radius) {
    if (!glow.a || radius <= 0) {
        return;
    }
    for (int y = 0; y < size.y; y++) {
        for (int x = 0; x < size.x; x++) {
            color* c = &data[y * size.x + x];
            const float dx = (2 * x + 1.0f) / size.x - 1, dy = (2 * y + 1.0f) / size.y - 1;
            const byte a = (byte) (glow.a * (1 - float_smoothstep(sqrtf(dx * dx + dy * dy) / radius)));
            if (!c->a) {
                *c = a ? (color) { glow.r, glow.g, glow.b, a } : *c;
            } else {
                const byte under = c->a;
                *c = color_mix(glow, *c, a / 255.0f);
                c->a = byte_max(under, a);
            }
        }
    }
}
