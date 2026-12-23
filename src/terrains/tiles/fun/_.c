// a tile terrain as colliders2 reads it, gathered once for a run of bodies on it: its realm's solid blocks and its
//  chunks' trees (trees: room for each of its children)
static collider_grid2 tile_ground(ecs* world, entity terrain, collider_tree2* trees) {
    collider_grid2 ground = { .trees = trees, .depth = chunk2_depth, .stride = sizeof(TileNode) };
    if (!zox_valid(terrain) || !zox_has(terrain, Chunk2Parent) || !zox_has(terrain, Scale1)) {
        return ground;
    }
    ground.scale = zox_getv(terrain, Scale1);
    iter blocks = zox_children(world, zox_get_parent(world, terrain));
    while (zox_children_next(blocks)) {
        for (int i = 0; i < blocks.count; i++) {
            const entity block = blocks.entities[i];
            if (zox_has(block, Block2)) {
                ground.solid[zox_getv(block, BlockIndex)] = zox_getv(block, BlockCollider) == zox_block_solid;
            }
        }
    }
    iter chunks = zox_children(world, terrain);
    while (zox_children_next(chunks)) {
        for (int i = 0; i < chunks.count; i++) {
            const entity chunk = chunks.entities[i];
            if (zox_has(chunk, Chunk2)) {
                trees[ground.count++] = (collider_tree2) { zox_get(chunk, TileNode), zox_getv(chunk, Chunk2Position) };
            }
        }
    }
    return ground;
}
