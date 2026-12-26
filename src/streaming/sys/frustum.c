// NOTE: uses zox_set here for children setting
// NOTE: I may need to thread lock/unlock ChunkEntities when reading
// block spawn delve function
void set_chunk_block_spawns_render_disabled(
    ecs *world,
    const VoxelNode *node,
    byte state)
{
    if (is_closed_VoxelNode(node)) {
        return;
    } else if (is_linked_VoxelNode(node)) {
        entity e = get_entity_VoxelNode(node);
#ifdef zox_safety_checks
        if (!zox_valid(e)) {
            return;
        }
#endif
        zox_set_tag(e, Invisible, state);
    } else if (has_children_VoxelNode(node)) {
        VoxelNode* kids = get_children_VoxelNode(node);
        for (int i = 0; i < octree_length; i++) {
            set_chunk_block_spawns_render_disabled(
                world,
                &kids[i],
                state);
        }
    }
}

void set_entity_render_disabled(
    ecs* world,
    entity e,
    byte disabled)
{
    if (!zox_valid(e)) {
        return;
    }
    zox_set_tag(e, Invisible, disabled);
    // NOTE: for 3D UIs
    zox_each_link(world, e, ElementLinks, element) {
        set_entity_render_disabled(world, element, disabled);
    }
    iter it2 = zox_children(world, e);
    while (zox_children_next(it2)) {
        for (int j = 0; j < it2.count; j++) {
            entity e2 = it2.entities[j];
#ifdef zox_safety_checks
            if (!zox_valid(e2)) {
                continue;
            }
#endif
            set_entity_render_disabled(world, e2, disabled);
        }
    }

}

// Fast AABB cull using positive-vertex trick (drop-in replacement)
byte aabb_in_frustum_fast(
    const plane *planes,
    bounds b,
    float eps)
{
    for (int i = 0; i < 6; ++i) {
        const plane p = planes[i];
        // choose farthest vertex in direction of plane normal
        float3 pv = {
            b.center.x + (p.normal.x >= 0.0f ? b.extents.x : -b.extents.x),
            b.center.y + (p.normal.y >= 0.0f ? b.extents.y : -b.extents.y),
            b.center.z + (p.normal.z >= 0.0f ? b.extents.z : -b.extents.z)
        };
        if (float3_dot(p.normal, pv) - p.distance > eps) return 0; // outside
    }
    return 1; // intersects/inside
}

// whether a camera sees any of a box: its frustum planes and their bounding box (CameraPlanes, Position3DBounds)
//  - a quick sphere test, the frustum's bounding box, then the box's corners against each plane
//  - chunk_frustum_system per chunk and camera, tst camera_frustum
byte camera_sees_bounds(
    const plane* planes,
    const float6 frustum_bounds,
    const bounds b)
{
    const byte frustum_inwards = 1;
    return is_sphere_in_frustum(planes, b.center, float3_length(b.extents)) &&
        is_bounds_in_position_bounds(frustum_bounds, b) &&
        is_in_frustum(planes, b, frustum_inwards);
}


// sets a chunk's Invisible tag and its meshes', block spawns' and characters'
static inline void chunk_frustum_set(ecs* world, entity e, byte hidden) {
    zox_set_tag(e, Invisible, hidden);
    entity meshes[zox_chunk_meshes_max];
    const uint meshes_count = get_chunk_meshes(world, e, meshes);
    for (uint j = 0; j < meshes_count; j++) {
        zox_set_tag(meshes[j], Invisible, hidden);
    }
    if (zox_has(e, BlocksSpawned)) {
        // its octree locked while walked, writers can run alongside (thread_safety.md)
        spinlock* lock = zox_octree_lock(world, e);
        zox_octree_read_begin(lock);
        set_chunk_block_spawns_render_disabled(world, zox_get(e, VoxelNode), hidden);
        zox_octree_read_end(lock);
    }
    const ChunkEntities* entities = zox_get(e, ChunkEntities);
    for (int j = 0; j < entities->length; j++) {
        set_entity_render_disabled(world, entities->value[j], hidden);
    }
}

// TODO: Optimize this, perhaps with MegaChunks? Need to reduce the overall calls for >= 10k chunks
// this sets Invisible for chunks and their children, for those that turned
//  - by the cameras' places and lenses, still since zoxp_matrices_sync: it works their frustums out itself, their CameraPlanes
//    are written beside it by another worker
//  - its tags land at the merge before the main thread's draws, this frame's (tst cull_frame)
void chunk_frustum_system(iter* it) {
    // TODO: We can cache the cameras here
    byte ignore_low_lods = 0;
    zox_sys_on_begin();
    zox_sys_query();
    zox_sys_world();
    uint cameras_count = 0;
    zox_sys_query_begin();
    while (zox_sys_query_loop()) {
        cameras_count += it2.count;
    }
    if (!cameras_count) {
        // none streams (a test with no player, its own camera): nothing culled
        return;
    }
    float6 camera_bounds[cameras_count];
    plane camera_planes[cameras_count * zox_camera_planes];
    uint camera_count = 0;
    it2 = ecs_query_iter(world, query);
    while (zox_sys_query_loop()) {
        zox_sys_begin_2();
        zox_sys_in_2(Position3D);
        zox_sys_in_2(Rotation3D);
        zox_sys_in_2(ProjectionMatrix);
        for (int j = 0; j < it2.count; j++) {
            zox_sys_i_2(Position3D, position);
            zox_sys_i_2(Rotation3D, rotation);
            zox_sys_i_2(ProjectionMatrix, projection);
            double3 corners[8];
            camera_frustum_get(float4x4_transform(position->value, rotation->value), projection->value, corners,
                &camera_bounds[camera_count], &camera_planes[camera_count * zox_camera_planes]);
            camera_count++;
        }
    }
    zox_sys_begin();
    zox_sys_in(Position3D);
    zox_sys_in(Bounds3D);
    zox_sys_in(VoxelNode);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Position3D, position);
        zox_sys_i(Bounds3D, bounds3);
        zox_sys_i(VoxelNode, voxels);
        // NOTE: Some quick skips for largest voxels
        if (ignore_low_lods == 2 && !voxels->value && is_closed_VoxelNode(voxels)) {
            continue;
        }
        // our bounds3D isn't centred, terrain chunks corner offset!
        bounds chunk_bounds = {
            .center = float3_add(position->value, bounds3->value),
            .extents = bounds3->value
        };
        float3_scale_p(&chunk_bounds.extents, fudge_frustum_extents);
        byte is_viewed = disable_frustum_culling;
        if (ignore_low_lods && voxels->value && is_closed_VoxelNode(voxels)) {
            is_viewed = 1;
        }
        for (uint k = 0; k < camera_count && !is_viewed; k++) {
            is_viewed = camera_sees_bounds(&camera_planes[k * zox_camera_planes], camera_bounds[k], chunk_bounds);
        }
        zox_sys_increment();
        if (zox_has(e, Invisible) != !is_viewed) {
            chunk_frustum_set(world, e, !is_viewed);
        }
    }
    zox_sys_on_end();
} zoxd_system(chunk_frustum_system);
