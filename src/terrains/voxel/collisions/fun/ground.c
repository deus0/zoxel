// a voxel terrain as colliders3 reads it (collider_grid3), both parts on their caller's stack

// what each voxel is to a body, once for a run of bodies on a terrain: voxel 0, an invalid block and one past the realm's
//  blocks are air, a block without a BlockCollider is solid
void voxel_ground_cells(ecs* world, const BlockLinks* blocks, byte cells[256]) {
    memset(cells, 0, 256);
    for (int i = 0; i < blocks->length && i < 255; i++) {
        const entity block = blocks->value[i];
        if (!zox_valid(block)) {
            continue;
        }
        const BlockCollider* collider = zox_get(block, BlockCollider);
        const byte value = collider ? collider->value : zox_block_solid;
        cells[i + 1] = value == zox_block_air ? 0 : collider_cell_solid |
            (value == zox_block_open ? collider_cell_open : value == zox_block_stairs ? collider_cell_step : 0);
    }
}

// a terrain's grid, holding nothing yet
collider_grid3 voxel_ground(ecs* world, entity terrain, const byte cells[256]) {
    return (collider_grid3) { .cells = cells, .scale = zox_getv(terrain, BlockScale), .depth = zox_getv(terrain, NodeDepth),
        .stride = sizeof(VoxelNode), .type_offset = octree_type_offset_VoxelNode, .active_stride = sizeof(ActiveOctree) };
}

// the trees of the chunks it holds (collider_grid3_hold), air where none is loaded
void voxel_ground_trees(ecs* world, const ChunkLinks* chunks, collider_grid3* grid, collider_tree3* trees) {
    grid->trees = trees;
    for (int z = 0; z < grid->size.z; z++) for (int y = 0; y < grid->size.y; y++) for (int x = 0; x < grid->size.x; x++, trees++) {
        const entity chunk = int3_hashmap_get(chunks->value, (int3) { grid->from.x + x, grid->from.y + y, grid->from.z + z });
        const VoxelNode* voxels = zox_valid(chunk) ? zox_get(chunk, VoxelNode) : NULL;
        *trees = (collider_tree3) { 0 };
        if (voxels) {
            const ActiveOctree* actives = zox_get(chunk, ActiveOctree);
            *trees = (collider_tree3) { voxels, active_octree_any(actives) ? actives : NULL, zox_getv(chunk, NodeDepth) };
        }
    }
}
