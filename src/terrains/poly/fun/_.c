// an island: noise hills stretched to use their whole range, a mountain in the middle, a round falloff
//  to the sea (the edges always under it); the same seed makes the same heights
void poly_height_generate(float* heights, int2 cells, float2 size, lint seed) {
    for (int z = 0; z <= cells.y; z++) {
        const float pz = size.y * ((float) z / cells.y);
        const float dz = (pz - size.y * 0.5f) / (size.y * 0.5f);
        for (int x = 0; x <= cells.x; x++) {
            const float px = size.x * ((float) x / cells.x);
            const float dx = (px - size.x * 0.5f) / (size.x * 0.5f);
            const double noise = perlin_octaves(px, pz, poly_terrain_frequency, (uint) seed, poly_terrain_octaves);
            // the coast moved in or out by slower noise: bays and headlands
            const double coast = perlin_octaves(pz, px, poly_terrain_frequency * 0.5f, (uint) seed + 1, 2);
            const float r = sqrtf(dx * dx + dz * dz);       // 0 in the middle, 1 at the edges' middles
            const float d = r + ((float) coast - 0.5f) * poly_terrain_coast;
            float e = clampf((1 - d) / 0.35f, 0, 1);       // land inside 0.65, sea past 1
            e = e * e * (3 - 2 * e);
            const float hills = clampf(((float) noise - 0.25f) / 0.5f, 0, 1);
            float peak = clampf(1 - r / 0.5f, 0, 1);          // a mountain in the middle half
            peak = peak * peak * (3 - 2 * peak);
            const float n = clampf(hills * poly_terrain_hills + peak * poly_terrain_peak, 0, 1);
            const float height = poly_terrain_height * powf(n, 1.3f) * e;
            heights[x + (size_t) z * (cells.x + 1)] = float_lerp(-2, height, e);
        }
    }
}

color_rgb poly_color_at(float height, float3 normal) {
    if (height < 0) {
        return (color_rgb) { 155, 140, 105 };
    }
    if (height < poly_terrain_sea + 0.5f) {
        return (color_rgb) { 220, 205, 150 };
    }
    if (normal.y < 0.75f) {
        return (color_rgb) { 120, 115, 110 };
    }
    if (height > 0.8f * poly_terrain_height) {
        return (color_rgb) { 240, 240, 245 };
    }
    return (color_rgb) { 90, 160, 70 };
}

static float poly_light_at(float3 normal, float3 light) {
    return 0.35f + 0.65f * fmaxf(0, float3_dot(normal, light));
}

static float3 poly_light_direction(void) {
    return float3_normalize((float3) { -0.5f, 1, -0.3f });
}
