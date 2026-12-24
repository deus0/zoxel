// the ground past a portal is loaded before anyone goes through: a camera near one makes the other a streamer (Streamer)
//  - only then: a streamer loads as much as a player does
void portal_stream_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_query();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(StreamSwept);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(StreamSwept, swept);
        const entity other = zox_get_link(world, e, PortalLink), terrain = zox_get_link(world, e, TerrainLink);
        const byte streams = zox_has(e, Streamer);
        byte wanted = 0;
        if (zox_valid(other) && zox_valid(terrain)) {
            const float3 at = zox_getv(other, Position3D);
            const float reach = streams ? portal_stream_distance * 1.25f : portal_stream_distance;
            zox_sys_query_begin();
            while (zox_sys_query_loop()) {
                for (int j = 0; j < it2.count; j++) {
                    const entity camera = it2.entities[j];
                    wanted |= zox_get_link(world, camera, StreamLink) == terrain && float3_distance(zox_getv(camera, Position3D), at) < reach;
                }
            }
        }
        if (wanted && !streams) {
            swept->value = stream_swept_none;   // all of it, whatever it had before
            zox_link(world, e, StreamLink, terrain);
            zox_add(e, Streamer);
        } else if (!wanted && streams) {
            zox_remove(e, Streamer);
        }
    }
    zox_sys_on_end();
} zoxd_system(portal_stream_system);
