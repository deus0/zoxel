// the ground past a portal is loaded before anyone goes through: a camera near one makes the other a streamer (Streamer)
//  - only then, and only portal_stream_far chunks round it: the rest comes once someone's there
//  - not one by a camera itself: the ground there is loaded already

// how far round a camera a terrain is always there whole (terrain_lod_near chunk columns, but for the one it's in)
static float portal_stream_loaded(ecs* world, entity terrain) {
    return zox_has(terrain, NodeDepth) && zox_has(terrain, BlockScale) ?
        int_max(0, terrain_lod_near - 1) * octree_size(zox_getv(terrain, NodeDepth)) * zox_getv(terrain, BlockScale) : 0;
}

void portal_stream_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_query();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Position3D);
    zox_sys_out(StreamSwept);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Position3D, position);
        zox_sys_o(StreamSwept, swept);
        const entity other = zox_get_link(world, e, PortalLink), terrain = zox_get_link(world, e, TerrainLink);
        const byte streams = zox_has(e, Streamer);
        byte wanted = 0, loaded = 0;
        if (zox_valid(other) && zox_valid(terrain)) {
            const float3 at = zox_getv(other, Position3D);
            const float reach = streams ? portal_stream_distance * 1.25f : portal_stream_distance;
            const float whole = portal_stream_loaded(world, terrain) * (streams ? 0.75f : 1);
            zox_sys_query_begin();
            while (zox_sys_query_loop()) {
                for (int j = 0; j < it2.count; j++) {
                    const entity camera = it2.entities[j];
                    if (zox_get_link(world, camera, StreamLink) == terrain) {
                        const float3 eye = zox_getv(camera, Position3D);
                        wanted |= float3_distance(eye, at) < reach;
                        loaded |= float3_distance(eye, position->value) < whole;
                    }
                }
            }
        }
        wanted &= !loaded;
        if (wanted && !streams) {
            swept->value = stream_swept_none;   // all of it, whatever it had before
            zox_setv(e, StreamerFar, portal_stream_far);
            zox_link(world, e, StreamLink, terrain);
            zox_add(e, Streamer);
        } else if (!wanted && streams) {
            zox_remove(e, Streamer);
        }
    }
    zox_sys_on_end();
} zoxd_system(portal_stream_system);
