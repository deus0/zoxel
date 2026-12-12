// A dungeon's boxes as voxels: what each voxel of a chunk becomes, from the boxes alone, at any detail
//  - a voxel is a block at full detail, hmultiplier blocks a side at lods (blocks low to high)
//  - air: any box's inside reaches it; wall: no inside does, but a box's walls (a block round its inside) do;
//    none: neither, the terrain's own
//  - walls only replace solid voxels: rock becomes dungeon walls, air stays air (a shaft opens to the sky, a cave
//    beside a room stays open)
//  - the same at every chunk border and in any order: a voxel looks only at the boxes, never its neighbours, and a
//    lod voxel is what its blocks at full detail would make (air over wall over none), tst dungeon_chunks
#define dungeon_voxel_none 0
#define dungeon_voxel_wall 1
#define dungeon_voxel_air 2
#define dungeon_chunk_boxes_max 96
#define dungeon_chunk_chests_max 16  // boxes crossing one chunk

// a box, grown by grow blocks each way, overlaps blocks low to high
static inline byte dungeon_box_overlaps(const DungeonBox* box, int3 low, int3 high, int grow) {
    const int3 max = dungeon_box_max(box);
    return box->min.x - grow <= high.x && max.x + grow >= low.x &&
        box->min.y - grow <= high.y && max.y + grow >= low.y &&
        box->min.z - grow <= high.z && max.z + grow >= low.z;
}

// what blocks low to high (a voxel) become
static inline byte dungeon_voxel_at(const DungeonBox* boxes, int count, int3 low, int3 high) {
    byte voxel = dungeon_voxel_none;
    for (int i = 0; i < count; i++) {
        if (dungeon_box_overlaps(&boxes[i], low, high, 0)) {
            return dungeon_voxel_air;
        }
        if (dungeon_box_overlaps(&boxes[i], low, high, 1)) {
            voxel = dungeon_voxel_wall;
        }
    }
    return voxel;
}

// a box's voxels in a chunk along an axis, grown by grow blocks, 0 if none (as towns' build_span)
static inline byte dungeon_span(int min, int max, int grow, int chunk_start, byte hmultiplier, byte length, int* from, int* to) {
    *from = int_max(floor_div(min - grow - chunk_start, hmultiplier), 0);
    *to = int_min(floor_div(max + grow - chunk_start, hmultiplier), length - 1);
    return *from <= *to;
}

// fills boxes into a chunk's voxels: chunk_block its first block, length voxels a side, hmultiplier blocks a voxel,
//  wall its walls' block; walls over solid voxels first, then insides carved (so the result is dungeon_voxel_at's);
//  the caller holds its octree lock. Returns its writes
static inline int dungeon_boxes_in_chunk(VoxelNode* voctree, byte depth, int3 chunk_block, byte hmultiplier, byte length,
    const DungeonBox* boxes, int count, byte wall)
{
    int changed = 0;
    for (byte pass = 0; pass < 2; pass++) {
        const int grow = pass ? 0 : 1;
        for (int i = 0; i < count; i++) {
            const DungeonBox* box = &boxes[i];
            const int3 max = dungeon_box_max(box);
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
                        const byte target = pass ? 0 : wall;
                        if (value == target || (!pass && !value)) {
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
