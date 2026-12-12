// NOTE: Carves its region's dungeons into a chunk as it generates: after towns, before its light (GenerateChunk at
//  zox_generate_terrain_dungeons, then zox_generate_terrain_sunlight)
//  - its region's dungeons: chunk, its tunk (TunkLink), its region (RegionLink), its dungeons and their boxes
//    (fun/region.c): the one layout, read at the chunk's own detail (fun/geometry.c), no neighbours needed
//  - waits for its region to finish generating: its dungeons and their rooms are spawned (deferred) before it does
//  - its walls the realm's BlockDungeonBricks, its glow stones (in its walls, at full detail) BlockGlowStone
//  - its chests (the realm's BlockChest, its direction in its block data) at full detail with block data alone, as
//    towns' furniture: a model doesn't show at lods
//  - a chunk no dungeon reaches is passed on untouched; a loaded chunk never comes here (load.c: straight to its
//    light), so saved edits stay
void dungeon_chunk_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(NodeDepth);
    zox_sys_in(ChunkPosition);
    zox_sys_out(GenerateChunk);
    zox_sys_out(VoxelNode);
    zox_sys_out(BlockDatas);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(NodeDepth, depth);
        zox_sys_i(ChunkPosition, cposition);
        zox_sys_o(GenerateChunk, generate);
        zox_sys_o(VoxelNode, voctree);
        BlockDatas* datas = BlockDatas_ ? &BlockDatas_[i] : NULL;
        if (generate->value != zox_generate_terrain_dungeons) {
            continue;
        }
        const entity tunk = zox_get_link(world, e, TunkLink);
        const entity region = zox_valid(tunk) ? zox_get_link(world, tunk, RegionLink) : 0;
        if (zox_valid(region) && zox_getv(region, GenerateRegion) != zox_generate_region_end) {
            continue;
        }
        const entity terrain = zox_get_parent(world, e);
        const entity realm = zox_valid(terrain) ? zox_get_parent(world, terrain) : 0;
        const entity wall = zox_valid(realm) ? zox_get_child_by_id(world, realm, zox_id(BlockDungeonBricks)) : 0;
        const byte wall_id = zox_valid(wall) ? zox_getv(wall, BlockIndex) : 0;
        const entity glow = zox_valid(realm) ? zox_get_child_by_id(world, realm, zox_id(BlockGlowStone)) : 0;
        const byte glow_id = zox_valid(glow) ? zox_getv(glow, BlockIndex) : 0;
        if (zox_valid(region) && wall_id) {
            const byte terrain_depth = zox_getv(terrain, NodeDepth);
            const int3 low = chunk_position_to_block_position(cposition->value, terrain_depth);
            const int3 high = int3_add(low, int3_single(octree_size(terrain_depth) - 1));
            DungeonBox boxes[dungeon_chunk_boxes_max];
            const int count = dungeon_boxes_in(world, region, low, high, boxes, dungeon_chunk_boxes_max);
            if (count) {
                // its octree locked while written, readers can run alongside (thread_safety.md)
                spinlock* lock = zox_octree_lock(world, e);
                zox_octree_lock_begin(lock);
                dungeon_boxes_in_chunk(voctree, depth->value, low, octree_size(terrain_depth - depth->value),
                    octree_size(depth->value), boxes, count, wall_id, glow_id);
                zox_octree_lock_end(lock);
            }
            const entity chest = depth->value == terrain_depth && datas ?
                zox_get_child_by_id(world, realm, zox_id(BlockChest)) : 0;
            DungeonChestSpot chests[dungeon_chunk_chests_max];
            const int chests_count = zox_valid(chest) ?
                dungeon_chests_in(world, region, low, high, chests, dungeon_chunk_chests_max) : 0;
            if (chests_count) {
                spinlock* lock = zox_octree_lock(world, e);
                zox_octree_lock_begin(lock);
                dungeon_chests_in_chunk(voctree, datas, depth->value, low, chests, chests_count, zox_getv(chest, BlockIndex));
                zox_octree_lock_end(lock);
            }
        }
        generate->value = zox_generate_terrain_sunlight;
    }
    zox_sys_on_end();
} zoxd_system(dungeon_chunk_system);
