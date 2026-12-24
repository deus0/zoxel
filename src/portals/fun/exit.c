// The place a body comes out at

// a body's box kept inside a portal's edges, its middle's place across it (it straddles the portal: its half behind is in
//  the hole, as wide as the portal); one bigger than the portal is centred
//  - one with little room either side comes out as far across as it went in, not pulled to the middle: its hole's wider
static inline float3 portal_fit(const quad3* q, const obb* box, float3 position) {
    float3 local = quad3_local(q, position);
    const float room = q->half.x - obb_reach(box, float4_rotate_float3(q->rotation, (float3) { 1, 0, 0 }));
    const float x = room < portal_side_room ? q->half.x : room;
    const float y = float_max(0, q->half.y - obb_reach(box, float4_rotate_float3(q->rotation, (float3) { 0, 1, 0 })));
    local.x = clampf(local.x, -x, x);
    local.y = clampf(local.y, -y, y);
    return quad3_world(q, local);
}

// the way through the blocks behind a portal for a body going in or coming out, `deep` past its surface
//  - as wide as the body where it is, and a block's middle more, if its point's in front of the portal: it doesn't catch
//    on the blocks either side of a narrow one
static inline obb portal_hole(const quad3* q, const obb* box, float3 point, float scale, float deep) {
    const float across = fabsf(quad3_local(q, box->centre).x) + obb_reach(box, float4_rotate_float3(q->rotation, (float3) { 1, 0, 0 }));
    const byte wider = across > q->half.x && fabsf(quad3_local(q, point).x) < q->half.x;
    obb hole = obb_new(q->position, q->rotation, (float3) { wider ? across + scale * 0.5f : q->half.x, q->half.y, deep * 0.5f });
    hole.centre = float3_sub(hole.centre, float3_scale(hole.axes[2], deep * 0.5f));
    return hole;
}

// is there room for a body out in front of a portal: its chunk loaded, no block in the way
static byte portal_exit_clear(ecs* world, entity terrain, const quad3* out, obb box) {
    if (!zox_valid(terrain) || !zox_has(terrain, ChunkLinks)) {
        return 1;   // nothing there to be in
    }
    byte cells[256];
    collider_grid3 grid;
    if (!portal_ground(world, terrain, cells, &grid)) {
        return 0;
    }
    const ChunkLinks* chunks = zox_get(terrain, ChunkLinks);
    const float reach = obb_reach(&box, quad3_normal(out));
    float3 local = quad3_local(out, portal_fit(out, &box, box.centre));
    local.z = reach + grid.scale * 0.1f;    // out in front, however far from it the body still is
    box.centre = quad3_world(out, local);
    box.half = float3_scale(box.half, 0.9f);    // it may graze the floor it comes out on
    const int3 at = collider_grid3_cell(&grid, box.centre);
    const entity chunk = int3_hashmap_get(chunks->value, (int3) { at.x >> grid.depth, at.y >> grid.depth, at.z >> grid.depth });
    if (!zox_valid(chunk) || !zox_has(chunk, VoxelNode) || zox_has(chunk, Generating)) {
        return 0;
    }
    const float3 bounds = obb_bounds(&box);
    const int held = collider_grid3_hold(&grid, collider_grid3_cell(&grid, float3_sub(box.centre, bounds)),
        collider_grid3_cell(&grid, float3_add(box.centre, bounds)), 0);
    collider_tree3 trees[held];
    spinlock* locks[held];
    const int locked = voxel_ground_trees(world, chunks, &grid, trees, locks);
    const byte blocked = collider_grid3_overlaps(&grid, box, box.centre, collider_cell_solid);
    zox_octree_locks_read_end(locks, locked);
    return !blocked;
}
