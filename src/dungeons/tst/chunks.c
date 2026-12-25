// tst: dungeon_chunks, a layout carved into chunks one at a time (fun/geometry.c), pure: octrees, no world
//  - one layout at negative blocks (its middle -37, -61), floor at -2: rooms cross the chunk layer at y 0, corridors
//    and rooms cross x and z chunk borders, a shaft rises through ground topped at 15 into the air chunks over it
//  - ground: chunks under y 16 all stone (1), over it all air (0)
//  - every voxel of every chunk as the layout says (dungeon_voxel_at): air inside, floor, ceiling and walls in stone, the rest the
//    terrain's own (none of a far chunk changed, nor the air the shaft's walls reach)
//  - the same chunks carved in reverse order, and one unloaded (freed) and carved again: the same voxels
//  - lods: the chunks at 8 and 4 voxels a side (2 and 4 blocks a voxel) as their full detail voxels make them (air
//    over wall over terrain), through the same chunk borders
//  - the antithesis: carved without one corridor, the chunks fail the same comparison
#define zox_tst_dc_depth 4     // a chunk's full detail: 16 blocks
#define zox_tst_dc_ground 15   // the ground's top block
#define zox_tst_dc_wall 7
#define zox_tst_dc_glow 9
#define zox_tst_dc_floor 5
#define zox_tst_dc_ceiling 6
static const DungeonBlocks zox_tst_dc_blocks = { zox_tst_dc_wall, zox_tst_dc_floor, zox_tst_dc_ceiling, zox_tst_dc_glow };
// the block of a dungeon_voxel_ (none: the terrain's)
static const byte zox_tst_dc_of[] = { 0, zox_tst_dc_wall, 0, zox_tst_dc_glow, zox_tst_dc_floor, zox_tst_dc_ceiling };

typedef struct {
    int3 from;      // chunk positions, inclusive
    int3 to;
    int count;
    VoxelNode* chunks;
    byte depth;
} zox_tst_dc_grid;

static inline int zox_tst_dc_index(const zox_tst_dc_grid* g, int3 c) {
    const int3 size = int3_add(int3_sub(g->to, g->from), int3_one);
    return (c.x - g->from.x) + size.x * ((c.y - g->from.y) + size.y * (c.z - g->from.z));
}

static inline int3 zox_tst_dc_chunk(const zox_tst_dc_grid* g, int index) {
    const int3 size = int3_add(int3_sub(g->to, g->from), int3_one);
    return (int3) { g->from.x + index % size.x, g->from.y + (index / size.x) % size.y, g->from.z + index / (size.x * size.y) };
}

// a chunk's terrain: stone under the ground's top, air over it (each chunk wholly one or the other)
static inline byte zox_tst_dc_terrain(int y) {
    return y <= zox_tst_dc_ground;
}

static inline void zox_tst_dc_fresh(VoxelNode* node, int3 c) {
    octree_create(node, sizeof(VoxelNode), zox_tst_dc_terrain(c.y * 16));
}

// carves a layout's boxes reaching a chunk, as dungeon_boxes_in gathers them
static inline int zox_tst_dc_carve(const zox_tst_dc_grid* g, int index, const DungeonBox* boxes, int count) {
    const int3 c = zox_tst_dc_chunk(g, index);
    const int3 low = int3_scale(c, 16);
    const int3 high = int3_add(low, int3_single(15));
    DungeonBox reaching[dungeon_chunk_boxes_max];
    int reaching_count = 0;
    for (int i = 0; i < count && reaching_count < dungeon_chunk_boxes_max; i++) {
        if (dungeon_box_overlaps(&boxes[i], low, high, boxes[i].wall)) {
            reaching[reaching_count++] = boxes[i];
        }
    }
    const byte length = octree_size(g->depth);
    return dungeon_boxes_in_chunk(&g->chunks[index], g->depth, low, octree_size(zox_tst_dc_depth - g->depth), length,
        reaching, reaching_count, zox_tst_dc_blocks);
}

static inline void zox_tst_dc_make(zox_tst_dc_grid* g, int3 from, int3 to, byte depth) {
    g->from = from;
    g->to = to;
    g->depth = depth;
    const int3 size = int3_add(int3_sub(to, from), int3_one);
    g->count = size.x * size.y * size.z;
    g->chunks = malloc(sizeof(VoxelNode) * g->count);
    for (int i = 0; i < g->count; i++) {
        zox_tst_dc_fresh(&g->chunks[i], zox_tst_dc_chunk(g, i));
    }
}

static inline void zox_tst_dc_free(zox_tst_dc_grid* g) {
    for (int i = 0; i < g->count; i++) {
        close_VoxelNode(&g->chunks[i]);
    }
    free(g->chunks);
}

// voxels unlike the layout's (each voxel's blocks through dungeon_voxel_at, its terrain's where none)
static inline int zox_tst_dc_wrong(const zox_tst_dc_grid* g, const DungeonBox* boxes, int count, int3* first) {
    int wrong = 0;
    const byte length = octree_size(g->depth);
    const int blocks = octree_size(zox_tst_dc_depth - g->depth);
    for (int i = 0; i < g->count; i++) {
        const int3 low = int3_scale(zox_tst_dc_chunk(g, i), 16);
        byte3 p;
        for (p.x = 0; p.x < length; p.x++) for (p.y = 0; p.y < length; p.y++) for (p.z = 0; p.z < length; p.z++) {
            const int3 v_low = int3_add(low, int3_scale(byte3_to_int3(p), blocks));
            const int3 v_high = int3_add(v_low, int3_single(blocks - 1));
            const byte terrain = zox_tst_dc_terrain(v_low.y);
            const byte voxel = dungeon_voxel_at(boxes, count, v_low, v_high);
            const byte expected = voxel == dungeon_voxel_none || !terrain ? terrain : zox_tst_dc_of[voxel];
            if (getv_VoxelNode(&g->chunks[i], g->depth, p) != expected) {
                if (!wrong) {
                    *first = v_low;
                }
                wrong++;
            }
        }
    }
    return wrong;
}

static inline int zox_tst_dc_different(const zox_tst_dc_grid* a, const zox_tst_dc_grid* b) {
    int different = 0;
    const byte length = octree_size(a->depth);
    for (int i = 0; i < a->count; i++) {
        byte3 p;
        for (p.x = 0; p.x < length; p.x++) for (p.y = 0; p.y < length; p.y++) for (p.z = 0; p.z < length; p.z++) {
            different += getv_VoxelNode(&a->chunks[i], a->depth, p) != getv_VoxelNode(&b->chunks[i], b->depth, p);
        }
    }
    return different;
}

void zox_tst_dungeon_chunks_check(ecs* world) {
    (void) world;
    const int2 center = { -37, -61 };
    const byte2 zone = { 100, 76 };
    DungeonLayout layout;
    dungeon_layout(&layout, 4321, center, zone, -2);
    zox_tst_check(dungeon_layout_shaft(&layout, zox_tst_dc_ground), "no shaft dug");
    DungeonBox boxes[dungeon_rooms_max + dungeon_corridors_max];
    const int count = dungeon_layout_boxes(&layout, boxes);
    // every chunk its walls reach, and a ring of chunks round them none do
    const int3 from = { floor_div(center.x - zone.x / 2, 16) - 1, -2, floor_div(center.y - zone.y / 2, 16) - 1 };
    const int3 to = { floor_div(center.x + zone.x / 2, 16) + 1, 1, floor_div(center.y + zone.y / 2, 16) + 1 };
    zox_tst_dc_grid forward, reverse;
    zox_tst_dc_make(&forward, from, to, zox_tst_dc_depth);
    zox_tst_dc_make(&reverse, from, to, zox_tst_dc_depth);
    int carved = 0, untouched = 0, crossing_y = 0;
    for (int i = 0; i < forward.count; i++) {
        const int writes = zox_tst_dc_carve(&forward, i, boxes, count);
        carved += writes > 0;
        untouched += !writes;
        crossing_y += writes > 0 && zox_tst_dc_chunk(&forward, i).y == 0;
    }
    for (int i = reverse.count - 1; i >= 0; i--) {
        zox_tst_dc_carve(&reverse, i, boxes, count);
    }
    zox_log("[tst] [metric] dungeon_chunks [%i] rooms [%i] corridors: [%i] of [%i] chunks carved, [%i] in the layer over y 0",
        layout.rooms_count, layout.corridors_count, carved, forward.count, crossing_y);
    int3 first = int3_zero;
    const int wrong = zox_tst_dc_wrong(&forward, boxes, count, &first);
    zox_tst_check(!wrong, "[%i] voxels unlike the layout, the first at [%i %i %i]", wrong, first.x, first.y, first.z);
    zox_tst_check(carved > 4 && untouched > 4 && crossing_y > 0, "carved [%i] chunks, [%i] untouched, [%i] over y 0: "
        "the layout doesn't cross the borders the test is for", carved, untouched, crossing_y);
    zox_tst_check(!zox_tst_dc_different(&forward, &reverse), "chunks carved in reverse order differ");
    // a shaft's top in the air chunks: its walls left air, its inside air
    const DungeonBox* shaft = &layout.corridors[layout.corridors_count - 1];
    const int3 over = { shaft->min.x - 1, zox_tst_dc_ground + 1, shaft->min.z - 1 };
    const int3 over_chunk = { floor_div(over.x, 16), 1, floor_div(over.z, 16) };
    zox_tst_check(!getv_VoxelNode(&forward.chunks[zox_tst_dc_index(&forward, over_chunk)], zox_tst_dc_depth,
        int3_to_byte3((int3) { over.x - over_chunk.x * 16, 0, over.z - over_chunk.z * 16 })), "the shaft's walls were built in the air");
    // unloaded (freed) and carved again
    const int again = zox_tst_dc_index(&forward, (int3) { floor_div(layout.rooms[0].min.x, 16), floor_div(layout.rooms[0].min.y, 16),
        floor_div(layout.rooms[0].min.z, 16) });
    close_VoxelNode(&reverse.chunks[again]);
    zox_tst_dc_fresh(&reverse.chunks[again], zox_tst_dc_chunk(&reverse, again));
    zox_tst_check(zox_tst_dc_carve(&reverse, again, boxes, count) > 0, "the entrance's chunk carved nothing");
    zox_tst_check(!zox_tst_dc_different(&forward, &reverse), "a chunk unloaded and carved again differs");
    // lods, through the same borders
    for (byte depth = zox_tst_dc_depth - 1; depth >= zox_tst_dc_depth - 2; depth--) {
        zox_tst_dc_grid lod;
        zox_tst_dc_make(&lod, from, to, depth);
        for (int i = 0; i < lod.count; i++) {
            zox_tst_dc_carve(&lod, i, boxes, count);
        }
        const int lod_wrong = zox_tst_dc_wrong(&lod, boxes, count, &first);
        zox_tst_check(!lod_wrong, "at depth [%i], [%i] voxels unlike their blocks at full detail, the first at [%i %i %i]",
            depth, lod_wrong, first.x, first.y, first.z);
        // the same as its full detail voxels: air if any is, else floor, ceiling, wall
        int unlike = 0;
        const int blocks = octree_size(zox_tst_dc_depth - depth);
        for (int i = 0; i < lod.count; i++) {
            byte3 p;
            const byte length = octree_size(depth);
            for (p.x = 0; p.x < length; p.x++) for (p.y = 0; p.y < length; p.y++) for (p.z = 0; p.z < length; p.z++) {
                byte any_air = 0, any_wall = 0, any_floor = 0, any_ceiling = 0;
                const byte terrain = zox_tst_dc_terrain(zox_tst_dc_chunk(&lod, i).y * 16 + p.y * blocks);
                for (int x = 0; x < blocks; x++) for (int y = 0; y < blocks; y++) for (int z = 0; z < blocks; z++) {
                    const byte v = getv_VoxelNode(&forward.chunks[i], zox_tst_dc_depth, (byte3) { p.x * blocks + x, p.y * blocks + y, p.z * blocks + z });
                    any_air |= terrain && !v;
                    any_wall |= v == zox_tst_dc_wall;
                    any_floor |= v == zox_tst_dc_floor;
                    any_ceiling |= v == zox_tst_dc_ceiling;
                }
                const byte expected = any_air ? 0 : any_floor ? zox_tst_dc_floor : any_ceiling ? zox_tst_dc_ceiling :
                    any_wall ? zox_tst_dc_wall : terrain;
                unlike += getv_VoxelNode(&lod.chunks[i], depth, p) != expected;
            }
        }
        zox_tst_check(!unlike, "at depth [%i], [%i] voxels unlike their full detail voxels", depth, unlike);
        zox_tst_dc_free(&lod);
    }
    // the antithesis: one corridor short
    zox_tst_dc_grid short_one;
    zox_tst_dc_make(&short_one, from, to, zox_tst_dc_depth);
    for (int i = 0; i < short_one.count; i++) {
        zox_tst_dc_carve(&short_one, i, boxes, count - 2);
    }
    zox_tst_check(zox_tst_dc_wrong(&short_one, boxes, count, &first) > 0, "chunks carved a corridor short passed the comparison");
    zox_tst_dc_free(&short_one);
    zox_tst_dc_free(&forward);
    zox_tst_dc_free(&reverse);
}
