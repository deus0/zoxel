// A dungeon's boxes as voxels: what each voxel of a chunk becomes, from the boxes alone, at any detail
//  - a voxel is a block at full detail, hmultiplier blocks a side at lods (blocks low to high)
//  - air: any box's inside reaches it; floor: no inside does, but the slab under one; ceiling: else the slab over one;
//    wall: else a box's walls (its wall thick round its inside) do;
//    light: a block of those at full detail that's a glow stone of a box's (dungeon_box_lights); none: the terrain's own
//  - walls only replace solid voxels: rock becomes dungeon walls, air stays air (a shaft opens to the sky, a cave
//    beside a room stays open)
//  - the same at every chunk border and in any order: a voxel looks only at the boxes, never its neighbours, and a
//    lod voxel is what its blocks at full detail would make (air over floor over ceiling over wall over none), tst dungeon_chunks
#define dungeon_voxel_none 0
#define dungeon_voxel_wall 1
#define dungeon_voxel_air 2
#define dungeon_voxel_light 3
#define dungeon_voxel_floor 4
#define dungeon_voxel_ceiling 5
#define dungeon_chunk_boxes_max 96
#define dungeon_chunk_chests_max 16  // boxes crossing one chunk

// The inclusive bounds of a nonempty layout, including every box's walls.
static inline void dungeon_bounds(const DungeonBox* boxes, int count, int3* low, int3* high) {
    *low = int3_sub(boxes[0].min, int3_single(boxes[0].wall));
    *high = int3_add(dungeon_box_max(&boxes[0]), int3_single(boxes[0].wall));
    for (int i = 1; i < count; i++) {
        const int3 min = int3_sub(boxes[i].min, int3_single(boxes[i].wall));
        const int3 max = int3_add(dungeon_box_max(&boxes[i]), int3_single(boxes[i].wall));
        *low = (int3) { int_min(low->x, min.x), int_min(low->y, min.y), int_min(low->z, min.z) };
        *high = (int3) { int_max(high->x, max.x), int_max(high->y, max.y), int_max(high->z, max.z) };
    }
}

// a box, grown by grow blocks each way, overlaps blocks low to high
static inline byte dungeon_box_overlaps(const DungeonBox* box, int3 low, int3 high, int grow) {
    const int3 max = dungeon_box_max(box);
    return box->min.x - grow <= high.x && max.x + grow >= low.x &&
        box->min.y - grow <= high.y && max.y + grow >= low.y &&
        box->min.z - grow <= high.z && max.z + grow >= low.z;
}

// a box's glow stones, in its walls' inner face (a block out from its inside), seeded by its place, how many
//  - along each side every dungeon_light_spacing blocks from a seeded start, its corners left: a room's sides, a
//    corridor's long sides; at its middle's height (two blocks up in a box 4 tall or more, else one)
//  - a side a block long (a stair's step): one of its two sides now and then (a step in 4)
//  - a room 8 x 8 or more: one in its ceiling, near its middle
//  - one inside a box's air (a corridor opening it) or over terrain air isn't placed (the caller's, as walls)
static inline int dungeon_box_lights(const DungeonBox* box, int3* lights) {
    uint rng = seed_stream(position_seed(0x6C696768u, box->min), (uint) (box->size.x * 131 + box->size.y * 17 + box->size.z));
    const int3 max = dungeon_box_max(box);
    const int y = box->min.y + (box->size.y >= 4 ? 2 : 1);
    int count = 0;
    for (byte side = 0; side < 4; side++) {
        const byte runs_z = side < 2;   // -x and +x sides run along z, -z and +z along x
        const int length = runs_z ? box->size.z : box->size.x;
        const int out = side == 0 ? box->min.x - 1 : side == 1 ? max.x + 1 : side == 2 ? box->min.z - 1 : max.z + 1;
        const int start = runs_z ? box->min.z : box->min.x;
        if (length == 1) {
            const uint roll = seed_next(&rng);
            if (side % 2 == 0 && roll % 4 == 0 && count < dungeon_lights_max) {
                const int pick = side + (int) ((roll >> 8) & 1);
                const int at = pick == 0 ? box->min.x - 1 : pick == 1 ? max.x + 1 : pick == 2 ? box->min.z - 1 : max.z + 1;
                lights[count++] = pick < 2 ? (int3) { at, y, start } : (int3) { start, y, at };
            }
            continue;
        }
        if (length < 3) {
            continue;
        }
        for (int p = 1 + seed_next_range(&rng, 0, int_min(dungeon_light_spacing, length - 2)); p <= length - 2 &&
            count < dungeon_lights_max; p += dungeon_light_spacing) {
            lights[count++] = runs_z ? (int3) { out, y, start + p } : (int3) { start + p, y, out };
        }
    }
    if (box->size.x >= 8 && box->size.z >= 8 && count < dungeon_lights_max) {
        lights[count++] = (int3) { box->min.x + box->size.x / 2 - 1 + seed_next_range(&rng, 0, 3), max.y + 1,
            box->min.z + box->size.z / 2 - 1 + seed_next_range(&rng, 0, 3) };
    }
    return count;
}

// a block inside any box's air
static inline byte dungeon_boxes_inside(const DungeonBox* boxes, int count, int3 p) {
    for (int i = 0; i < count; i++) {
        if (dungeon_box_overlaps(&boxes[i], p, p, 0)) {
            return 1;
        }
    }
    return 0;
}

// a block a glow stone of a box's (one a block from it)
static inline byte dungeon_boxes_light(const DungeonBox* boxes, int count, int3 p) {
    int3 lights[dungeon_lights_max];
    for (int i = 0; i < count; i++) {
        if (!dungeon_box_overlaps(&boxes[i], p, p, 1)) {
            continue;
        }
        const int n = dungeon_box_lights(&boxes[i], lights);
        for (int k = 0; k < n; k++) {
            if (int3_equals(lights[k], p)) {
                return 1;
            }
        }
    }
    return 0;
}

// a box's slab under its inside (is_ceiling: over it), its walls thick, as a box of its own
static inline DungeonBox dungeon_box_slab(const DungeonBox* box, byte is_ceiling) {
    DungeonBox slab = *box;
    slab.min.y += is_ceiling ? box->size.y : -box->wall;
    slab.size.y = box->wall;
    return slab;
}

// what blocks low to high (a voxel) become
static inline byte dungeon_voxel_at(const DungeonBox* boxes, int count, int3 low, int3 high) {
    byte is_wall = 0, is_floor = 0, is_ceiling = 0;
    for (int i = 0; i < count; i++) {
        if (dungeon_box_overlaps(&boxes[i], low, high, 0)) {
            return dungeon_voxel_air;
        }
        const DungeonBox under = dungeon_box_slab(&boxes[i], 0), over = dungeon_box_slab(&boxes[i], 1);
        is_wall |= dungeon_box_overlaps(&boxes[i], low, high, boxes[i].wall);
        is_floor |= dungeon_box_overlaps(&under, low, high, 0);
        is_ceiling |= dungeon_box_overlaps(&over, low, high, 0);
    }
    if (is_wall && int3_equals(low, high) && dungeon_boxes_light(boxes, count, low)) {
        return dungeon_voxel_light;
    }
    return is_floor ? dungeon_voxel_floor : is_ceiling ? dungeon_voxel_ceiling : is_wall ? dungeon_voxel_wall : dungeon_voxel_none;
}

// a box's voxels in a chunk along an axis, grown by grow blocks, 0 if none (as towns' build_span)
static inline byte dungeon_span(int min, int max, int grow, int chunk_start, byte hmultiplier, byte length, int* from, int* to) {
    *from = int_max(floor_div(min - grow - chunk_start, hmultiplier), 0);
    *to = int_min(floor_div(max + grow - chunk_start, hmultiplier), length - 1);
    return *from <= *to;
}

// fills boxes into a chunk's voxels: chunk_block its first block, length voxels a side, hmultiplier blocks a voxel,
//  walls over solid voxels first, ceilings then floors over them, then insides carved, then
//  at full detail glow stones in those (so the result is dungeon_voxel_at's); the caller holds its octree lock.
//  Returns its writes
static inline int dungeon_boxes_in_chunk(VoxelNode* voctree, byte depth, int3 chunk_block, byte hmultiplier, byte length,
    const DungeonBox* boxes, int count, DungeonBlocks blocks)
{
    int changed = 0;
    const byte targets[] = { blocks.wall, blocks.ceiling, blocks.floor, 0 };
    for (byte pass = 0; pass < 4; pass++) {
        const byte target = targets[pass];
        for (int i = 0; i < count; i++) {
            const DungeonBox slab = pass == 1 || pass == 2 ? dungeon_box_slab(&boxes[i], pass == 1) : boxes[i];
            const DungeonBox* box = &slab;
            const int3 max = dungeon_box_max(box);
            const int grow = pass ? 0 : box->wall;
            int3 from, to;
            if (!dungeon_span(box->min.x, max.x, grow, chunk_block.x, hmultiplier, length, &from.x, &to.x) ||
                !dungeon_span(box->min.y, max.y, grow, chunk_block.y, hmultiplier, length, &from.y, &to.y) ||
                !dungeon_span(box->min.z, max.z, grow, chunk_block.z, hmultiplier, length, &from.z, &to.z)) {
                continue;
            }
            for (int x = from.x; x <= to.x; x++) {
                for (int y = from.y; y <= to.y; y++) {
                    for (int z = from.z; z <= to.z; z++) {
                        const byte3 position = { x, y, z };
                        const byte value = getv_VoxelNode(voctree, depth, position);
                        if (value == target || !value) {
                            continue;
                        }
                        // inheriting: a closed node opened keeps its value round the voxel (set_clean zeroes it)
                        set_VoxelNode(voctree, depth, position, target);
                        changed++;
                    }
                }
            }
        }
    }
    if (hmultiplier != 1 || !blocks.glow) {
        return changed;
    }
    int3 lights[dungeon_lights_max];
    for (int i = 0; i < count; i++) {
        const int n = dungeon_box_lights(&boxes[i], lights);
        for (int k = 0; k < n; k++) {
            const int3 p = int3_sub(lights[k], chunk_block);
            if (p.x < 0 || p.y < 0 || p.z < 0 || p.x >= length || p.y >= length || p.z >= length ||
                dungeon_boxes_inside(boxes, count, lights[k])) {
                continue;
            }
            const byte3 position = int3_to_byte3(p);
            const byte value = getv_VoxelNode(voctree, depth, position);
            if (value == blocks.wall || value == blocks.floor || value == blocks.ceiling) {
                set_VoxelNode(voctree, depth, position, blocks.glow);
                changed++;
            }
        }
    }
    return changed;
}

// chests in a chunk at full detail (its first block chunk_block): the chest block, its direction in its block data
static inline int dungeon_chests_in_chunk(VoxelNode* voctree, BlockDatas* datas, byte depth, int3 chunk_block,
    const DungeonChestSpot* chests, int count, byte chest) {
    const int length = octree_size(depth);
    int written = 0;
    for (int i = 0; i < count; i++) {
        const int3 p = int3_sub(chests[i].at, chunk_block);
        if (p.x < 0 || p.y < 0 || p.z < 0 || p.x >= length || p.y >= length || p.z >= length) {
            continue;
        }
        set_VoxelNode(voctree, depth, int3_to_byte3(p), chest);
        set_block_data(datas, int3_to_byte3(p), 1 + chests[i].direction);
        written++;
    }
    return written;
}
