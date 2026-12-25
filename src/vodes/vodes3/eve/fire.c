// a burning block's vox spawned (BlockFire, a torch): its flames rise off it, a particle streamer, gone with it
void block_fire_spawned_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const entity block = zox_get_link(world, e, BlockLink);
        const entity chunk = zox_get_link(world, e, ChunkLink);
        const entity terrain = zox_valid(chunk) ? zox_get_parent(world, chunk) : 0;
        if (!zox_valid(block) || !zox_has(block, BlockFire) || !zox_valid(terrain)) {
            continue;
        }
        const byte data = zox_has(chunk, BlockDatas) ? get_block_data(zox_get(chunk, BlockDatas), zox_getv(e, VoxelLocalPosition)) : 0;
        const float scale = get_chunk_scale(zox_getv(chunk, NodeDepth), zox_getv(terrain, NodeDepth), zox_getv(terrain, BlockScale));
        const float3 off = float4_rotate_float3(block_direction_rotation(block_data_direction(data)), zox_getv(block, BlockFire));
        const entity fire = zox_ins(world, prefab_block_fire);
        zox_setv(fire, Position3D, float3_add(zox_getv(e, Position3D), float3_scale(off, scale)));
        zox_setv(fire, Color, zox_getv(block, BlockFireColor));
        zox_set_parent_non_fragment(world, fire, e);
    }
}
