// Streamer components added to cameras
void stream_position_system(iter* it) {
    zox_sys_on_begin();
    if (zox_cameras_disable_streaming) {
        return;
    }
    byte dbg_log = 0;
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Position3D);
    zox_sys_out(StreamPosition);
    zox_sys_out(StreamPosition2);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        entity terrain = zox_get_link(world, e, StreamLink);
        zox_sys_i(Position3D, position);
        zox_sys_o(StreamPosition, point3);
        zox_sys_o(StreamPosition2, point2);
        if (!zox_valid(terrain) || !zox_has(terrain, BlockScale) || !zox_has(terrain, NodeDepth)) {
            continue;
        }
        float tscale = zox_getv(terrain, BlockScale);
        byte ndepth = zox_getv(terrain, NodeDepth);
        short length = octree_size(ndepth);
        int3 npoint = real_position_to_chunk_position(position->value, length, tscale);
        // half a block past an edge it keeps its old chunk, each axis: walking to and fro on one streams nothing again
        const float3 margin = float3_single(0.5f * tscale);
        const int3 lower = real_position_to_chunk_position(float3_sub(position->value, margin), length, tscale);
        const int3 upper = real_position_to_chunk_position(float3_add(position->value, margin), length, tscale);
        npoint.x = point3->value.x == lower.x || point3->value.x == upper.x ? point3->value.x : npoint.x;
        npoint.y = point3->value.y == lower.y || point3->value.y == upper.y ? point3->value.y : npoint.y;
        npoint.z = point3->value.z == lower.z || point3->value.z == upper.z ? point3->value.z : npoint.z;
        if (int3_equals(npoint, point3->value)) {
            continue;
        }
        point3->value = npoint;
        zox_add(e, StreamDirty);
        int2 npoint2 = (int2) { npoint.x, npoint.z };
        if (!int2_equals(point2->value, npoint2)) {
            point2->value = npoint2;
            zox_add(e, Stream2Dirty);
        }
        if (dbg_log) {
            zox_log("Streaming Dirty: %ix%ix%i", npoint.x, npoint.y, npoint.z);
        }
    }
    zox_sys_on_end();
} zoxd_system(stream_position_system);
