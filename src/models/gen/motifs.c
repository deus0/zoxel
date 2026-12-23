// Motifs: a solid block's bold pattern, one of a few shapes a block is known by (ModelMotifNode). A voxel's place in it
//  (motif_at) gives its feature, a stone, a slab, a stripe: one tone a feature, lit from above, a dark gap between
//  - in u, a 16th of a block, so a motif is as big at every depth
//  - each voxel is drawn as its nearest side's: borders are measured along that side, or a side lying on a gap is all gap
#define motif_far 1000.0f   // no border near

// a voxel's feature: its id, how far it is in from the feature's border (u), and toward its lit side (-1 to 1)
typedef struct {
    uint id;
    float edge, up;
    byte plain;     // the ground behind the features (spots', a web's)
    byte roll;      // 0 to 99, its colour's (motif_roll)
} MotifSpot;

static inline uint motif_hash(uint salt, int a, int b, int c) {
    uint h = salt ^ (uint) a * 73856093u ^ (uint) b * 19349663u ^ (uint) c * 83492791u;
    return noise_rand(&h);
}

// 0 to 99 a feature by its place, its colour's: spread evenly, neighbours far apart, so a few features don't all miss the
//  second colour as they would by chance
static inline byte motif_roll(uint salt, int a, int b, int c) {
    return (uint) ((a + 64) * 62 + (b + 64) * 83 + (c + 64) * 54 + salt % 100) % 100;
}

static inline float motif_unit(uint hash) {
    return (hash % 1024) / 1024.0f;
}

// the axis across the side nearest p: 0 x, 1 y, 2 z
static inline byte motif_side(float3 p) {
    const float x = float_min(p.x, 16 - p.x), y = float_min(p.y, 16 - p.y), z = float_min(p.z, 16 - p.z);
    return y <= x && y <= z ? 1 : x <= z ? 0 : 2;
}

// how far (u) from the line half way from a to b, points in boxes of size, along a side
static inline float motif_between(float3 a, float3 b, float3 size, byte side) {
    const float3 to = { side == 0 ? 0 : (b.x - a.x) / size.x, side == 1 ? 0 : (b.y - a.y) / size.y, side == 2 ? 0 : (b.z - a.z) / size.z };
    const float along = sqrtf(to.x * to.x + to.y * to.y + to.z * to.z);
    const float d = b.x * b.x + b.y * b.y + b.z * b.z - a.x * a.x - a.y * a.y - a.z * a.z;
    return along < 0.001f ? motif_far : d * 0.5f / along;
}

// cells round points scattered one a box of size: the nearest's, its point from p in at; upright: no y, posts
static MotifSpot motif_cells(float3 p, float3 size, uint salt, byte side, byte upright, float3* at) {
    const int3 cell = { floorf(p.x / size.x), upright ? 0 : floorf(p.y / size.y), floorf(p.z / size.z) };
    float3 points[27];
    uint ids[27];
    byte rolls[27];
    byte n = 0, first = 0;
    float nearest = motif_far * motif_far;
    for (int x = -1; x <= 1; x++) for (int y = -!upright; y <= !upright; y++) for (int z = -1; z <= 1; z++) {
        const int3 c = { cell.x + x, cell.y + y, cell.z + z };
        const uint h = motif_hash(salt, c.x, c.y, c.z);
        points[n] = (float3) { c.x + 0.15f + 0.7f * motif_unit(h) - p.x / size.x, upright ? 0 : c.y + 0.15f + 0.7f * motif_unit(h >> 7) - p.y / size.y,
            c.z + 0.15f + 0.7f * motif_unit(h >> 14) - p.z / size.z };
        const float d = points[n].x * points[n].x + points[n].y * points[n].y + points[n].z * points[n].z;
        ids[n] = h;
        rolls[n] = motif_roll(salt, c.x, c.y, c.z);
        if (d < nearest) {
            nearest = d;
            first = n;
        }
        n++;
    }
    float edge = motif_far;
    for (byte i = 0; i < n; i++) {
        if (i != first) {
            edge = float_min(edge, motif_between(points[first], points[i], size, side));
        }
    }
    *at = points[first];
    return (MotifSpot) { .id = ids[first], .roll = rolls[first], .edge = edge, .up = clampf(-at->y * 2.5f, -1, 1) };
}

// a grid's boxes: how far from the nearest side of its own
static inline float motif_box_edge(float at, float size) {
    const float in = at - floorf(at / size) * size;
    return float_min(in, size - in);
}

// bricks over a side, x across it and y up, every other row half a brick on
static MotifSpot motif_bricks(float2 p, float2 size, uint salt) {
    const int row = floorf(p.y / size.y);
    const float x = p.x + (row & 1) * size.x * 0.5f;
    return (MotifSpot) { .id = motif_hash(salt, floorf(x / size.x), row, 0), .roll = motif_roll(salt, floorf(x / size.x), row, 0),
        .up = (p.y / size.y - row) * 2 - 1, .edge = float_min(motif_box_edge(p.y, size.y), motif_box_edge(x, size.x)) };
}

// stripes of a field: v's whole numbers a stripe each, wide u across
static inline MotifSpot motif_stripe(float v, float wide, uint salt) {
    const int stripe = floorf(v);
    const float in = v - stripe;
    return (MotifSpot) { .id = (motif_hash(salt, stripe, 0, 0) & ~1u) | (stripe & 1), .roll = motif_roll(salt, stripe, 0, 0),
        .edge = float_min(in, 1 - in) * wide, .up = in * 2 - 1 };
}

// round scales in staggered rows, each hanging over the row under it
static MotifSpot motif_scales_at(float2 p, float size, uint salt) {
    const float tall = size * 0.5f, round = size * 0.58f;
    const int row = floorf(p.y / tall);
    MotifSpot spot = { 0 };
    for (int r = row + 2; r >= row - 1; r--) {      // the upper rows first
        const float x = p.x + (r & 1) * size * 0.5f;
        const int column = floorf(x / size);
        const float dx = x - (column + 0.5f) * size, dy = p.y - (r + 0.5f) * tall, d = sqrtf(dx * dx + dy * dy);
        if (d < round) {
            return (MotifSpot) { .id = motif_hash(salt, column, r, 0), .roll = motif_roll(salt, column, r, 0),
                .edge = round - d, .up = dy < -size * 0.2f ? -1 : 0 };
        }
    }
    return spot;
}

// strips three a square, one square's across and its neighbours' up
static MotifSpot motif_weave_at(float2 p, float size, uint salt) {
    const int x = floorf(p.x / size), y = floorf(p.y / size);
    const byte upright = (x + y) & 1;
    const float across = upright ? p.x : p.y, along = upright ? p.y : p.x, strip = size / 3;
    return (MotifSpot) { .id = (motif_hash(salt, x, y, floorf(across / strip)) & ~1u) | upright,
        .roll = motif_roll(salt, x, y, floorf(across / strip)), .edge = float_min(motif_box_edge(across, strip), motif_box_edge(along, size)), .up = 0 };
}

// crystals set in what's behind them (plain): cut diamonds, or cubes, a facet lit and a facet dark
static MotifSpot motif_gems_at(float3 p, float size, uint salt, byte side, byte cubes) {
    float3 at;
    MotifSpot spot = motif_cells(p, float3_single(size), salt, side, 0, &at);
    const float x = side == 0 ? 0 : fabsf(at.x), y = side == 1 ? 0 : fabsf(at.y), z = side == 2 ? 0 : fabsf(at.z);
    const float r = motif_unit(spot.id >> 4), out = cubes ? float_max(x, float_max(y, z)) : x + y + z;
    spot.edge = ((cubes ? 0.2f + 0.12f * r : 0.34f + 0.16f * r) - out) * size;
    spot.plain = spot.edge < 0;
    spot.up = at.x + at.z - at.y * 1.5f > 0 ? 1 : -1;
    return spot;
}

// straight cracks through the whole block, a side of each its own tone
static MotifSpot motif_fractures_at(float3 p, float size, uint salt, byte side) {
    MotifSpot spot = { .edge = motif_far };
    for (byte i = 0; i < 5; i++) {
        const uint h = motif_hash(salt, i, 0, 0), h2 = motif_hash(salt, i, 1, 0);
        const float3 n = float3_normalize((float3) { motif_unit(h) - 0.5f, motif_unit(h >> 8) - 0.5f, motif_unit(h2) - 0.5f });
        const float d = (p.x - 8) * n.x + (p.y - 8) * n.y + (p.z - 8) * n.z - (motif_unit(h2 >> 8) - 0.5f) * 12 * size;
        const float along = sqrtf(1 - (side == 0 ? n.x * n.x : side == 1 ? n.y * n.y : n.z * n.z));
        spot.id = spot.id * 2 + (d > 0);
        spot.edge = along < 0.3f ? spot.edge : float_min(spot.edge, fabsf(d) / along);     // flat along the side: no line
    }
    spot.id = motif_hash(salt, spot.id, 2, 0);
    return spot;
}

// a smooth field of waves, about -1 to 1
static inline float motif_waves(float3 p, float3 phase) {
    return (sinf(p.x * 0.32f + phase.x + sinf(p.z * 0.31f + phase.y)) + sinf(p.y * 0.38f + phase.y + sinf(p.x * 0.27f + phase.z)) +
        sinf(p.z * 0.35f + phase.z + sinf(p.y * 0.3f + phase.x))) / 3;
}

// where p (u) is in a motif of size (1 its usual), salt its seed's
static MotifSpot motif_at(motif_type motif, float3 p, float size, uint salt) {
    const float3 phase = { motif_unit(salt) * 6.28f, motif_unit(salt >> 5) * 6.28f, motif_unit(salt >> 11) * 6.28f };
    const byte side = motif_side(p);
    // on its side, across and up it; off the sides' ends, or a gap runs down every corner
    const float2 flat = { (side == 1 ? p.x : p.x + p.z) + 1.7f, (side == 1 ? p.z : p.y) + 1.1f };
    float3 at;
    MotifSpot spot;
    switch (motif) {
        case motif_cobbles:
            return motif_cells(p, float3_single(5.5f * size), salt, side, 0, &at);
        case motif_columns: {
            spot = motif_cells(p, float3_single(4.5f * size), salt, side, 1, &at);
            const float tall = 10 * size, y = p.y + motif_unit(spot.id >> 3) * tall;     // each broken at its own heights
            spot.edge = side == 1 ? spot.edge : float_min(spot.edge, motif_box_edge(y, tall));
            spot.up = side == 1 ? 0 : clampf((y - floorf(y / tall) * tall) * 2 - tall, -1, 1);
            spot.id = side == 1 ? spot.id : motif_hash(spot.id, floorf(y / tall), 0, 0);
            spot.roll = side == 1 ? spot.roll : (spot.roll + (int) floorf(y / tall) * 38) % 100;
            return spot;
        }
        case motif_slabs:
            return motif_bricks(flat, (float2) { 8 * size, 4 * size }, salt);
        case motif_flakes:
            spot = motif_cells(p, (float3) { 9 * size, 2.6f * size, 9 * size }, salt, side, 0, &at);
            spot.edge *= 1.7f;      // thin: its gaps thin too
            return spot;
        case motif_crystals:
            spot = motif_cells(p, float3_single(8 * size), salt, side, 0, &at);
            // split through its middle, a way its own
            spot.up = at.x * (motif_unit(spot.id >> 2) - 0.5f) + at.z * (motif_unit(spot.id >> 9) - 0.5f) - at.y * 0.4f > 0 ? 1 : -1;
            return spot;
        case motif_ripples:
            return motif_stripe((flat.y + 1.4f * sinf(flat.x * 0.55f / size + phase.x) + 0.8f * sinf(flat.x * 0.23f + phase.y)) /
                (3 * size), 3 * size, salt);
        case motif_swirls:
            return motif_stripe(motif_waves(float3_scale(p, 1 / size), phase) * 3.5f, 3 * size, salt);
        case motif_zigzags: {
            const float turn = 8 * size;
            return motif_stripe((flat.y + fabsf(flat.x - floorf(flat.x / turn) * turn - turn * 0.5f)) / (3 * size), 3 * size, salt);
        }
        case motif_scales:
            return motif_scales_at(flat, 6 * size, salt);
        case motif_spots: {
            // round on its side: the nearest point's distance along it, a size each, some left out
            spot = motif_cells(p, float3_single(6 * size), salt, side, 0, &at);
            const float x = side == 0 ? 0 : at.x, y = side == 1 ? 0 : at.y, z = side == 2 ? 0 : at.z;
            const float in = (0.2f + 0.2f * motif_unit(spot.id >> 4) - sqrtf(x * x + y * y + z * z)) * 6 * size;
            spot.plain = in < 0 || spot.edge < 0.5f || spot.id % 4 == 0;
            spot.edge = in;
            return spot;
        }
        case motif_web:
            spot = motif_cells(p, float3_single(8 * size), salt, side, 0, &at);
            spot.plain = spot.edge > 0.7f;
            return spot;
        case motif_weave:
            return motif_weave_at(flat, 5.34f * size, salt);
        case motif_gems:
        case motif_cubes:
            return motif_gems_at(p, 8 * size, salt, side, motif == motif_cubes);
        case motif_seams: {
            // two seams or so a side, a shard missing here and there
            const float wide = 12 * size, v = (flat.y + flat.x * 0.7f) / wide, in = (v - floorf(v)) * wide, shard = 2.6f * size;
            const int s = floorf((flat.x - flat.y * 0.4f) / shard);
            spot = (MotifSpot) { .id = motif_hash(salt, floorf(v), s, 0), .roll = motif_roll(salt, floorf(v), s, 0) };
            spot.edge = float_min(float_min(in, 3.4f * size - in), motif_box_edge(flat.x - flat.y * 0.4f, shard) + 0.3f);
            spot.plain = in > 3.4f * size || spot.id % 7 == 0;
            spot.up = spot.id & 8 ? 1 : -1;
            return spot;
        }
        case motif_drifts:
            return (MotifSpot) { .up = motif_waves(float3_scale(p, 0.8f / size), phase), .edge = motif_far };
        case motif_fractures:
            return motif_fractures_at(p, size, salt, side);
        default: {
            // a tile, or four in its place
            const float tile = 5.34f * size;
            const byte split = motif_hash(salt, floorf(flat.x / tile), floorf(flat.y / tile), side) % 5 < 2;
            const float s = split ? tile * 0.5f : tile;
            return (MotifSpot) { .id = motif_hash(salt, floorf(flat.x / s), floorf(flat.y / s), side + 3),
                .roll = motif_roll(salt, floorf(flat.x / s), floorf(flat.y / s), side),
                .up = (flat.y / s - floorf(flat.y / s)) * 2 - 1,
                .edge = float_min(motif_box_edge(flat.x, s), motif_box_edge(flat.y, s)) * (split ? 1.7f : 1) };
        }
    }
}

#define motif_shades 7      // its colour's, darkest first, then its gaps', then motif_accents of its second, of its third
#define motif_gap (motif_shades + 1)
#define motif_accents 3

// a voxel's place in the palette
static byte motif_voxel(const BlockMotif* m, float3 p, uint salt, uint* random) {
    const float size = m->size / 100.0f;
    MotifSpot spot = motif_at(m->motif, p, size, salt);
    const byte second = motif_gap + 2, third = second + motif_accents;      // their mid shades
    byte motif = m->motif;
    if (motif == motif_drifts) {
        const float soft = 4 + spot.up * 4 + motif_unit(noise_rand(random)) - 0.5f;
        return noise_rand(random) % 100 < 7 ? (m->second ? second : motif_shades) : int_clamp((int) roundf(soft), 1, motif_shades);
    }
    if (motif == motif_fractures) {
        return spot.edge < 0.5f ? (m->second ? second : motif_shades) : 2 + spot.id % 4;
    }
    if (motif == motif_gems || motif == motif_cubes || motif == motif_seams) {
        // most of its gems there, more the greater its share
        if (!spot.plain && (motif == motif_seams || spot.roll < 40 + m->second)) {
            return spot.edge < 0.6f ? motif_gap : (m->third && spot.id % 4 == 0 ? third : second) + (int) spot.up;
        }
        motif = motif_flakes;       // the stone they're in
        spot = motif_at(motif, p, size, salt + 1);
        spot.roll = 99;
        spot.edge = motif_far;      // no gaps between them, so its crystals stand out
    }
    if (!m->hard) {
        spot.edge += (motif_unit(noise_rand(random)) - 0.5f) * m->grain * 0.04f;
    }
    const int speck = noise_rand(random) % 100 < m->grain ? (noise_rand(random) & 1) * 2 - 1 : 0;
    // stripes light and dark by turns, others a tone each
    const byte striped = motif == motif_ripples || motif == motif_swirls || motif == motif_zigzags;
    // enough that one of a block's features takes it: stripes and crystals are few
    const byte share = m->second ? int_max(m->second, striped || motif == motif_crystals ? 26 : 18) : 0;
    // the spots few and small: every one coloured
    const byte colored = motif == motif_spots && m->second ? 1 + (m->third && spot.roll < 35) :
        spot.roll < share ? 1 : spot.roll < share + m->third ? 2 : 0;
    if (motif == motif_web) {    // its threads the second's, some of its cells the third's
        return !spot.plain ? (m->second ? second : 1) : colored == 2 ? third : 5 + speck;
    }
    if (spot.plain) {
        return 5 + speck;
    }
    if (motif == motif_spots && spot.edge < 0.6f) {
        return 1;       // its rim
    }
    const byte turns = striped || motif == motif_weave;
    if (spot.edge * 100 < (turns ? m->gap / 2 : m->gap)) {
        return motif_gap;
    }
    const int light = motif == motif_crystals ? spot.up : m->hard && spot.edge < 1.6f ? (spot.up > 0.25f) - (spot.up < -0.25f) : 0;
    if (colored) {
        return (colored == 1 ? second : third) + light;
    }
    const int tone = motif == motif_spots ? 2 : turns ? (spot.id & 1 ? 5 : 2) + (int) ((spot.id >> 3) % 2) : 3 + (int) ((spot.id >> 3) % 3);
    return int_clamp(tone + light + speck, 1, motif_shades);
}
