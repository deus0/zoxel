// where a way from one point to another meets a terrain's solid ground, 0 if it doesn't
//  - what bodies walk through (grass, an open door) isn't in the way, nor what isn't loaded
byte voxel_ground_ray(ecs* world, entity terrain, float3 from, float3 to, float3* point, float3* normal) {
    const entity realm = zox_get_link(world, terrain, RealmLink);
    if (!zox_has(terrain, ChunkLinks) || !zox_valid(realm) || !zox_has(realm, BlockLinks)) {
        return 0;
    }
    byte cells[256];
    voxel_ground_cells(world, zox_get(realm, BlockLinks), cells);
    collider_grid3 grid = voxel_ground(world, terrain, cells);
    if (grid.scale <= 0) {
        return 0;
    }
    const float3 lower = { float_min(from.x, to.x), float_min(from.y, to.y), float_min(from.z, to.z) };
    const float3 upper = { float_max(from.x, to.x), float_max(from.y, to.y), float_max(from.z, to.z) };
    const int held = collider_grid3_hold(&grid, collider_grid3_cell(&grid, lower), collider_grid3_cell(&grid, upper), 1);
    collider_tree3 trees[held];
    spinlock* locks[held];
    const int locked = voxel_ground_trees(world, zox_get(terrain, ChunkLinks), &grid, trees, locks);
    float along;
    const byte hit = collider_grid3_ray(&grid, from, to, &along, normal);
    zox_octree_locks_read_end(locks, locked);
    *point = float3_add(from, float3_scale(float3_sub(to, from), along));
    return hit;
}
