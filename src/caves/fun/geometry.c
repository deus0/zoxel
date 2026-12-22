// Segments as voxels: what's open in a chunk, from the segments alone, at any detail
//  - a voxel is open when its middle is within a segment's radius of its line: at lods too, so a tunnel keeps its size
//    and the ground over it stays closed far away
//  - the same at every chunk border and in any order: a voxel looks at the segments, never its neighbours

static inline byte cave_segment_holds(const CaveSegment* s, float3 p) {
    const float3 line = float3_sub(s->end, s->start);
    const float length = float3_dot(line, line);
    const float t = length > 0 ? float_max(0, float_min(1, float3_dot(float3_sub(p, s->start), line) / length)) : 0;
    return float3_distance_squared(p, float3_lerp(s->start, s->end, t)) < s->radius * s->radius;
}

// a voxel, blocks along each side from its lowest corner
static inline byte cave_voxel_open(const CaveSegments* segments, int3 low, byte blocks) {
    const float3 middle = float3_add(int3_to_float3(low), float3_single(blocks * 0.5f));
    for (int i = 0; i < segments->length; i++) {
        if (cave_segment_holds(&segments->value[i], middle)) {
            return 1;
        }
    }
    return 0;
}

static inline float3 cave_segment_low(const CaveSegment* s) {
    return float3_sub(float3_min(s->start, s->end), float3_single(s->radius));
}

static inline float3 cave_segment_high(const CaveSegment* s) {
    return float3_add(float3_max(s->start, s->end), float3_single(s->radius));
}

// its box reaches blocks low to high (inclusive)
static inline byte cave_segment_reaches(const CaveSegment* s, int3 low, int3 high) {
    const float3 a = cave_segment_low(s), b = cave_segment_high(s);
    return a.x <= high.x + 1 && b.x >= low.x && a.y <= high.y + 1 && b.y >= low.y && a.z <= high.z + 1 && b.z >= low.z;
}

// opens the segments in a chunk's voxels: chunk_block its first block, length voxels a side of blocks each, from its
//  floor row up (1 keeps the world's bottom closed); its caller holds its octree lock. Returns the voxels opened
static inline int cave_carve(VoxelNode* voctree, byte depth, int3 chunk_block, byte blocks, byte floor,
    const CaveSegments* segments)
{
    const int last = octree_size(depth) - 1;
    const float3 origin = int3_to_float3(chunk_block);
    int opened = 0;
    for (int i = 0; i < segments->length; i++) {
        const CaveSegment* s = &segments->value[i];
        const float3 low = float3_sub(cave_segment_low(s), origin), high = float3_sub(cave_segment_high(s), origin);
        const int3 from = { int_max(floorf(low.x / blocks), 0), int_max(floorf(low.y / blocks), floor),
            int_max(floorf(low.z / blocks), 0) };
        const int3 to = { int_min(floorf(high.x / blocks), last), int_min(floorf(high.y / blocks), last),
            int_min(floorf(high.z / blocks), last) };
        for (int x = from.x; x <= to.x; x++) for (int y = from.y; y <= to.y; y++) for (int z = from.z; z <= to.z; z++) {
            const float3 middle = float3_add(origin, (float3) { (x + 0.5f) * blocks, (y + 0.5f) * blocks, (z + 0.5f) * blocks });
            const byte3 position = { x, y, z };
            if (cave_segment_holds(s, middle) && getv_VoxelNode(voctree, depth, position)) {
                set_VoxelNode(voctree, depth, position, 0);
                opened++;
            }
        }
    }
    return opened;
}
