// Surfaces: what a box of furniture is made of (ModelSurfaceNode), drawn on each of its sides as shades of its own colour
//  - in u, a 16th of a block, from the box's low corner, so a grain is as big at every depth
//  - a side's pattern runs along its longer way, along the ground if both are the same

// a surface's shades, darkest first: the colour itself the middle one
#define surface_shades 5
#define surface_plain 2
const float surface_shade_factors[surface_end][surface_shades] = {
    [surface_wood] = { 0.62f, 0.84f, 1, 1.1f, 1.2f },
    [surface_staves] = { 0.62f, 0.84f, 1, 1.1f, 1.2f },
    [surface_rings] = { 0.55f, 0.8f, 1, 1.08f, 1.15f },
    [surface_metal] = { 0.6f, 0.8f, 1, 1.3f, 1.8f },
    [surface_cloth] = { 0.75f, 0.9f, 1, 1.08f, 1.15f },
    [surface_straw] = { 0.6f, 0.8f, 1, 1.12f, 1.25f },
    [surface_clay] = { 0.72f, 0.88f, 1, 1.08f, 1.16f },
};

// a spot on a box's side: along its pattern and across it, the side's size the same way
typedef struct {
    float2 at, size;
    float voxel;        // a voxel's size, a line's width at least
    byte wall;          // an upright side
    byte upright;       // its pattern runs up it
} SurfaceSpot;

// p from the box's low corner, axis the side's (0 x, 1 y, 2 z)
static SurfaceSpot surface_spot(surface_type surface, float3 p, float3 size, byte axis, float voxel) {
    SurfaceSpot s = { .voxel = float_max(0.5f, voxel), .wall = axis != 1 };
    s.at = (float2) { axis == 0 ? p.z : p.x, axis == 1 ? p.z : p.y };
    s.size = (float2) { axis == 0 ? size.z : size.x, axis == 1 ? size.z : size.y };
    if (s.size.y > s.size.x || (surface == surface_staves && s.wall)) {
        s.at = (float2) { s.at.y, s.at.x };
        s.size = (float2) { s.size.y, s.size.x };
        s.upright = s.wall;
    }
    return s;
}

// how far in from the side's rim
static inline float surface_rim(const SurfaceSpot* s) {
    return float_min(float_min(s->at.x, s->size.x - s->at.x), float_min(s->at.y, s->size.y - s->at.y));
}

static byte surface_wood_shade(const SurfaceSpot* s, uint salt) {
    const byte planks = s->size.y < 6 ? 1 : (byte) (s->size.y / 4 + 0.5f);
    const float width = s->size.y / planks;
    const int plank = s->at.y / width;
    const float in = s->at.y - plank * width;
    if (plank && in < s->voxel) {
        return 0;   // the seam between two
    }
    const uint own = motif_hash(salt, plank, 0, 0);
    if (width >= 3 && s->size.x >= 8 && own % 3 == 0) {
        const float x = (s->at.x - 2 - (s->size.x - 4) * motif_unit(own >> 4)) * 0.6f, y = in - width * 0.5f;
        const float knot = x * x + y * y;
        if (knot < 1) {
            return knot > 0.3f;
        }
    }
    // a line of grain wanders across its plank, broken into streaks; a plank is a pale or a dark one
    const int line = floorf((in + 0.5f * sinf(s->at.x * 0.35f + own % 7)) * 2);
    const uint streaks = motif_hash(salt, plank, line, 1);
    const int streak = (s->at.x + streaks % 8) / (3 + (streaks >> 4) % 5);
    const uint roll = motif_hash(streaks, streak, 0, 0) % 100, tone = (own >> 12) % 3;
    return roll < 14 + tone * 16 ? surface_plain - 1 : roll > 90 - (2 - tone) * 18 ? surface_plain + 1 : surface_plain;
}

static byte surface_rings_shade(const SurfaceSpot* s) {
    if (surface_rim(s) < s->voxel) {
        return 0;
    }
    const float x = s->at.x - s->size.x * 0.5f, y = s->at.y - s->size.y * 0.5f;
    return (int) (sqrtf(x * x + y * y) / 0.7f) & 1 ? surface_plain + 1 : surface_plain - 1;
}

static byte surface_metal_shade(const SurfaceSpot* s, uint salt) {
    if (s->size.y < 3 && s->size.x >= 8 && !s->upright) {      // a hoop: a rivet each 4 u
        const float x = s->at.x - floorf(s->at.x / 4) * 4 - 2, y = s->at.y - s->size.y * 0.5f;
        return fabsf(x) < 0.5f && fabsf(y) < 0.5f ? surface_shades - 1 : surface_plain;
    }
    if (s->size.y < 3) {        // a thin piece: one edge lit
        return s->at.y > s->size.y - s->voxel ? surface_plain + 1 : surface_plain;
    }
    if (surface_rim(s) < s->voxel) {
        const float up = s->upright ? s->at.x : s->at.y;
        return s->wall && up < s->voxel ? surface_plain - 1 : surface_plain + 1;
    }
    // a scratch or a dent in some of its 4 u squares
    const int2 cell = { s->at.x / 4, s->at.y / 4 };
    const uint own = motif_hash(salt, cell.x, cell.y, 0);
    const float x = s->at.x - cell.x * 4 - 1 - 2 * motif_unit(own >> 4), y = s->at.y - cell.y * 4 - 1 - 2 * motif_unit(own >> 12);
    if (own % 5 < 2) {
        return fabsf(x - y) < s->voxel * 0.6f && fabsf(x) < 1.3f ? surface_plain + 1 : surface_plain;
    }
    return own % 5 == 2 && x * x + y * y < 0.7f ? surface_plain - 1 : surface_plain;
}

static byte surface_cloth_shade(const SurfaceSpot* s) {
    const float rim = surface_rim(s);
    const byte wide = s->size.y >= 4;
    if (wide && rim >= s->voxel && rim < s->voxel * 2) {
        return (int) floorf(s->at.x + s->at.y) & 1 ? surface_plain + 2 : surface_plain;     // its hem's stitches
    }
    return ((int) s->at.x + (int) s->at.y) & 1 ? surface_plain - 1 : surface_plain;
}

static byte surface_straw_shade(const SurfaceSpot* s, uint salt) {
    const int line = s->at.y * 2;
    const uint strands = motif_hash(salt, line, 0, 0);
    const float at = s->at.x + strands % 8, tall = 2 + (strands >> 4) % 3;
    const uint own = motif_hash(strands, at / tall, 0, 0) % 10;
    return own < 1 ? 0 : own < 4 ? 1 : own < 7 ? 2 : own < 9 ? 3 : 4;
}

// rings left round it as it was thrown, uneven, a dark or a pale speck here and there
static byte surface_clay_shade(const SurfaceSpot* s, uint salt) {
    const uint speck = motif_hash(salt, (int) (s->at.x * 1.5f), (int) (s->at.y * 1.5f), 0) % 24;
    if (speck < 2) {
        return speck ? surface_plain + 2 : 0;
    }
    const float up = s->upright ? s->at.x : s->at.y, round = s->upright ? s->at.y : s->at.x;
    const float ring = sinf(up * 2.1f + 0.5f * sinf(round * 0.25f + salt % 7));
    return !s->wall || fabsf(ring) < 0.5f ? surface_plain : ring > 0 ? surface_plain + 1 : surface_plain - 1;
}

// a spot's shade, 0 to surface_shades - 1, salt its box's
static byte surface_shade(surface_type surface, const SurfaceSpot* s, uint salt) {
    switch (surface) {
        case surface_rings:
            return surface_rings_shade(s);
        case surface_metal:
            return surface_metal_shade(s, salt);
        case surface_cloth:
            return surface_cloth_shade(s);
        case surface_straw:
            return surface_straw_shade(s, salt);
        case surface_clay:
            return surface_clay_shade(s, salt);
        default:
            return surface_wood_shade(s, salt);
    }
}
