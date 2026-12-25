// A boulder from a seed: a ball of 80 triangles, its corners pushed in and out, sides cut flat, then stretched to fill a box
//  - the same seed's the same rock; every corner shared, so it's closed; its faces each a shade, mossy where they look up
#define rock_points 42
#define rock_faces 80
#define rock_rough 0.22f        // how far in its corners go, of its radius
#define rock_cuts 6             // flat sides
#define rock_cut_least 0.62f    // how near its middle they are
#define rock_cut_most 0.85f
#define rock_shades 0.12f       // its faces' colours differ by
#define rock_moss_up 0.75f      // a face looks up this much: it's mossy

typedef struct {
    float3 points[rock_points];
    byte3 faces[rock_faces];
} rock_shape;

static byte rock_middle(rock_shape* rock, int* count, byte a, byte b) {
    const float3 middle = float3_normalize(float3_add(rock->points[a], rock->points[b]));
    for (int i = 12; i < *count; i++) {
        if (float3_distance(rock->points[i], middle) < 1e-3f) {
            return i;
        }
    }
    rock->points[*count] = middle;
    return (*count)++;
}

// a ball: an icosahedron, each face made four
static void rock_ball(rock_shape* rock) {
    const float t = 1.618034f;
    const float3 points[12] = { { -1, t, 0 }, { 1, t, 0 }, { -1, -t, 0 }, { 1, -t, 0 }, { 0, -1, t }, { 0, 1, t },
        { 0, -1, -t }, { 0, 1, -t }, { t, 0, -1 }, { t, 0, 1 }, { -t, 0, -1 }, { -t, 0, 1 } };
    const byte3 faces[20] = { { 0, 11, 5 }, { 0, 5, 1 }, { 0, 1, 7 }, { 0, 7, 10 }, { 0, 10, 11 }, { 1, 5, 9 }, { 5, 11, 4 },
        { 11, 10, 2 }, { 10, 7, 6 }, { 7, 1, 8 }, { 3, 9, 4 }, { 3, 4, 2 }, { 3, 2, 6 }, { 3, 6, 8 }, { 3, 8, 9 }, { 4, 9, 5 },
        { 2, 4, 11 }, { 6, 2, 10 }, { 8, 6, 7 }, { 9, 8, 1 } };
    int count = 12;
    for (int i = 0; i < 12; i++) {
        rock->points[i] = float3_normalize(points[i]);
    }
    for (int i = 0; i < 20; i++) {
        const byte a = faces[i].x, b = faces[i].y, c = faces[i].z;
        const byte ab = rock_middle(rock, &count, a, b), bc = rock_middle(rock, &count, b, c), ca = rock_middle(rock, &count, c, a);
        rock->faces[i * 4] = (byte3) { a, ab, ca };
        rock->faces[i * 4 + 1] = (byte3) { b, bc, ab };
        rock->faces[i * 4 + 2] = (byte3) { c, ca, bc };
        rock->faces[i * 4 + 3] = (byte3) { ab, bc, ca };
    }
}

static inline float rock_next(uint* state, float min, float max) {
    return min + (max - min) * (seed_next(state) % 10000) / 9999.0f;
}

// filling a box this half its size, round its middle
void rock_generate(rock_shape* rock, uint seed, float3 half) {
    uint state = seed_stream(seed, 0x0C);
    rock_ball(rock);
    for (int i = 0; i < rock_points; i++) {
        rock->points[i] = float3_scale(rock->points[i], 1 - rock_next(&state, 0, rock_rough));
    }
    for (int k = 0; k < rock_cuts; k++) {
        const float up = rock_next(&state, -1, 1), round = rock_next(&state, 0, 2 * (float) M_PI), flat = sqrtf(1 - up * up);
        const float3 way = { flat * cosf(round), up, flat * sinf(round) };
        const float off = rock_next(&state, rock_cut_least, rock_cut_most);
        for (int i = 0; i < rock_points; i++) {
            const float over = float3_dot(rock->points[i], way) - off;
            if (over > 0) {
                rock->points[i] = float3_sub(rock->points[i], float3_scale(way, over));
            }
        }
    }
    float3 low = float3_single(9), high = float3_single(-9);
    for (int i = 0; i < rock_points; i++) {
        low = float3_min(low, rock->points[i]);
        high = float3_max(high, rock->points[i]);
    }
    for (int i = 0; i < rock_points; i++) {
        const float3 p = rock->points[i];
        rock->points[i] = (float3) { ((p.x - low.x) / (high.x - low.x) * 2 - 1) * half.x,
            ((p.y - low.y) / (high.y - low.y) * 2 - 1) * half.y, ((p.z - low.z) / (high.z - low.z) * 2 - 1) * half.z };
    }
}

// flat shaded: every triangle its own three corners, one colour
void build_rock_mesh(MeshVertices* vertices, MeshIndicies* indices, MeshColors* colors, uint seed, float3 half, color_rgb stone, color_rgb moss) {
    rock_shape rock;
    rock_generate(&rock, seed, half);
    resize_MeshVertices(vertices, rock_faces * 3);
    resize_MeshIndicies(indices, rock_faces * 3);
    resize_MeshColors(colors, rock_faces * 3);
    uint state = seed_stream(seed, 0x0D);
    for (int i = 0; i < rock_faces; i++) {
        const float3 points[3] = { rock.points[rock.faces[i].x], rock.points[rock.faces[i].y], rock.points[rock.faces[i].z] };
        const float3 out = float3_cross(float3_sub(points[1], points[0]), float3_sub(points[2], points[0]));
        const byte mossy = float3_length(out) > 1e-8f && float3_normalize(out).y > rock_moss_up;
        const color_rgb tint = mossy ? moss : stone;
        const float shade = 1 - rock_next(&state, 0, rock_shades);
        for (int k = 0; k < 3; k++) {
            vertices->value[i * 3 + k] = points[k];
            indices->value[i * 3 + k] = i * 3 + k;
            colors->value[i * 3 + k] = color_glow((color_rgb) { tint.r * shade, tint.g * shade, tint.b * shade }, 0);
        }
    }
}
