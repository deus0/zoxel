// a grid of heights as a shape: row-major vertices (cells.x + 1 by cells.y + 1) over size metres, two triangles a cell,
//  their diagonal from its first corner to its last. Read past its sides it's as high as its edge
typedef struct {
    const float* heights;
    int2 cells;
    float2 size;
} collider_heights3;

static inline float collider_height_index(const float* heights, int2 cells, int x, int z) {
    x = int_clamp(x, 0, cells.x);
    z = int_clamp(z, 0, cells.y);
    return heights[x + (size_t) z * (cells.x + 1)];
}

// Height and rise in each axis across the selected triangle.
typedef struct {
    float height;
    float rise_x;
    float rise_z;
} collider_height_sample;

static inline collider_height_sample collider_sample_height(
    const float* heights, int2 cells, float2 size, float x, float z
) {
    const float gx = clampf(x / size.x, 0, 1) * cells.x;
    const float gz = clampf(z / size.y, 0, 1) * cells.y;
    const int i = int_min((int) gx, cells.x - 1);
    const int j = int_min((int) gz, cells.y - 1);
    const float fx = gx - i;
    const float fz = gz - j;
    const float h00 = collider_height_index(heights, cells, i, j);
    const float h11 = collider_height_index(heights, cells, i + 1, j + 1);
    float rise_x, rise_z;
    if (fx >= fz) {
        const float h10 = collider_height_index(heights, cells, i + 1, j);
        rise_x = h10 - h00;
        rise_z = h11 - h10;
    } else {
        const float h01 = collider_height_index(heights, cells, i, j + 1);
        rise_x = h11 - h01;
        rise_z = h01 - h00;
    }
    return (collider_height_sample) { h00 + fx * rise_x + fz * rise_z, rise_x, rise_z };
}

static inline float collider_height_at(const float* heights, int2 cells, float2 size, float x, float z) {
    return collider_sample_height(heights, cells, size, x, z).height;
}

static inline float3 collider_height_normal(const float* heights, int2 cells, float2 size, float x, float z) {
    const collider_height_sample sample = collider_sample_height(heights, cells, size, x, z);
    const float dx = sample.rise_x / (size.x / cells.x);
    const float dz = sample.rise_z / (size.y / cells.y);
    return float3_normalize((float3) { -dx, 1, -dz });
}

static inline float3 collider_height_vertex(const float* heights, int2 cells, float2 size, int x, int z) {
    return (float3) {
        size.x * ((float) x / cells.x),
        collider_height_index(heights, cells, x, z),
        size.y * ((float) z / cells.y)
    };
}

// where a line from one point to another first goes under it: how far along (0 to 1) and the way out there; 0 if it
//  doesn't, or begins under it. Looked at a few times a cell, then halved to the place
static inline byte collider_heights_ray(collider_heights3 ground, const float3 from, const float3 to, float* along, float3* normal) {
    const float cell = fminf(ground.size.x / ground.cells.x, ground.size.y / ground.cells.y);
    const float3 way = float3_sub(to, from);
    const int steps = int_clamp((int) ceilf(float3_length(way) / (cell * 0.25f)), 4, 256);
    float over = 0;
    for (int i = 0; i <= steps; i++) {
        const float t = i / (float) steps;
        const float3 at = float3_add(from, float3_scale(way, t));
        if (at.y >= collider_height_at(ground.heights, ground.cells, ground.size, at.x, at.z)) {
            over = t;
            continue;
        }
        if (!i) {
            return 0;
        }
        float under = t;
        for (byte k = 0; k < 16; k++) {
            const float middle = (over + under) * 0.5f;
            const float3 p = float3_add(from, float3_scale(way, middle));
            if (p.y >= collider_height_at(ground.heights, ground.cells, ground.size, p.x, p.z)) {
                over = middle;
            } else {
                under = middle;
            }
        }
        *along = over;
        *normal = collider_height_normal(ground.heights, ground.cells, ground.size, from.x + way.x * over, from.z + way.z * over);
        return 1;
    }
    return 0;
}
