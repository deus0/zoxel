void prefab_add_streamer(ecs* world, entity e) {
    zox_add(e, Streamer);
    zox_setv(e, StreamerLevel, stream_level_region);
    zox_set(e, StreamPosition, { int3_zero });
    zox_set(e, StreamPosition2, { int2_zero });
    zox_set(e, StreamRow, { -1 });
    zox_set(e, StreamSwept, { stream_swept_none });
    zox_set(e, BlockScale, { 0 });
    zox_set(e, NodeDepth, { 0 });
    // NOTE: Camera didnt have these initially before
}

entity spawn_prefab_streamer(ecs *world) {
    zox_prefab();
    prefab_add_streamer(world, e);
    zox_set(e, Position3D, { float3_zero });
    return e;
}
