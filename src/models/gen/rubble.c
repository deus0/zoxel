static inline uint scatter_rand(uint* state) {
    uint x = *state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *state = x;
    return x;
}

static inline byte scatter_rand_byte(
    uint* state,
    byte min,
    byte max)
{
    return min + (byte)(scatter_rand(state) % (uint)(max - min + 1));
}

// tufts of grass: count stalks, each a column of its own (stalks between them, not every column filled: a carpet of
//  them looked like a mass), tallest near the block's middle, seeded by the model
//  - a stalk's height: max_height times 0.35 to 1, less out towards the edges (half at a corner)
//  - its voxels a colour each from range, so a stalk shades along it
void build_vox_tufts(
    VoxelNode* voxels,
    byte depth,
    byte2 range,
    byte max_height,
    uint count,
    uint seed)
{
    const byte length = octree_size(depth);
    const uint mask = (uint) length - 1;
    uint state = 0x9e3779b9u ^ (seed * 747796405u) ^ ((uint) depth << 24);
    if (count > (uint) length * length) {
        count = (uint) length * length;
    }
    byte filled[length][length];
    memset(filled, 0, sizeof(filled));
    const float half = (length - 1) * 0.5f;
    uint tries = count * 8;
    for (uint placed = 0; placed < count && tries; tries--) {
        const uint random = scatter_rand(&state);
        const byte x = (byte) (random & mask);
        const byte z = (byte) ((random >> 8) & mask);
        if (filled[x][z]) {
            continue;
        }
        filled[x][z] = 1;
        placed++;
        const float out = float_max(float_abs(x - half), float_abs(z - half)) / half;    // 0 middle, 1 edge
        const float tall = (0.35f + 0.65f * (scatter_rand(&state) % 1000) / 1000.0f) * (1 - 0.5f * out);
        const byte height = (byte) int_max(1, (int) (max_height * tall));
        for (byte y = 0; y < height; y++) {
            set_voxel_safe(voxels, depth, (byte3) { x, y, z }, scatter_rand_byte(&state, range.x, range.y));
        }
    }
}

