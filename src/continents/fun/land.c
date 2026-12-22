// A cell of a continent's maps from the plates round it, each weighing less the further it is than the nearest, so nothing
//  steps where two or three of them meet
//  - uplift: each two plates near by how fast they close on each other, the most on the line between them
//  - land: their heights, pushed up or down by the uplift, broken by noise. Coasts are where that crosses the sea's level
//  - all of it by the cell's place in the world, so two continents' maps run on into each other
static const float continent_plate_blend = 1.4f;    // cells a plate's weight fades over
static const float continent_plate_cutoff = 0.01f;  // under this a plate adds nothing
static const float continent_warp = 12;             // cells the plates' lines bend, about a third of it mostly
static const float continent_uplift_height = 80;    // of a LandMap's, where two plates close at their fastest
static const float continent_rough = 150;           // what noise adds or takes: bays, capes, islands, hills
static const float continent_middle_height = 124;   // the least the world's middle cells are, less further out

// -1 to 1, over wave cells
static inline float continent_noise(float2 at, float wave, uint seed, byte octaves) {
    return (float) perlin_octaves(noise_positiver2 + at.x, noise_positiver2 + at.y, 1 / wave, seed, octaves) * 2 - 1;
}

static void continent_land_at(const ContinentPlate* plates, byte count, uint world_seed, int2 position, int2 cell,
    byte* land, byte* uplift)
{
    const float2 centre = { cell.x + 0.5f, cell.y + 0.5f };
    const float2 place = { position.x * continent_dividor + centre.x, position.y * continent_dividor + centre.y };
    const float2 at = {
        centre.x + continent_noise(place, 11, seed_stream(world_seed, 2), 3) * continent_warp,
        centre.y + continent_noise(place, 11, seed_stream(world_seed, 3), 3) * continent_warp };
    float weights[continent_plates_near], nearest = continent_dividor * 4, total = 0;
    for (byte i = 0; i < count; i++) {
        weights[i] = float2_distance(at, plates[i].position);
        nearest = float_min(nearest, weights[i]);
    }
    for (byte i = 0; i < count; i++) {
        weights[i] = float_max(expf(-(weights[i] - nearest) / continent_plate_blend) - continent_plate_cutoff, 0);
        total += weights[i];
    }
    float height = 0, closing = 0;
    for (byte i = 0; i < count; i++) {
        if (!weights[i]) {
            continue;
        }
        weights[i] /= total;
        height += plates[i].height * weights[i];
        for (byte j = 0; j < i; j++) {
            if (!weights[j]) {
                continue;
            }
            const float2 to = float2_sub(plates[i].position, plates[j].position);
            const float2 drift = float2_sub(plates[j].drift, plates[i].drift);
            const float distance = float_max(float2_distance(plates[i].position, plates[j].position), 0.01f);
            // 4 of both weights is 1 on the line, half the drifts' sum is 1 at their fastest
            closing += 4 * weights[i] * weights[j] * (drift.x * to.x + drift.y * to.y) / distance / 2;
        }
    }
    height += closing * continent_uplift_height + continent_noise(place, 9, seed_stream(world_seed, 4), 4) * continent_rough;
    const float middle = continent_dividor / 2.0f;
    const float2 out = { place.x - middle, place.y - middle };
    height = float_max(height, continent_middle_height - (out.x * out.x + out.y * out.y) * 4);
    *land = (byte) clampf(height, 0, 255);
    *uplift = (byte) clampf(continent_uplift_still + closing * 127, 0, 255);
}
