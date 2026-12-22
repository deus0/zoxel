entity spawn_canvas3(ecs *world, entity prefab, float3 position, float scale, int2 size) {
    zox_instance(prefab);
    zox_set_unique_name(e, "canvas3");
    zox_setv(e, Position3D, position);
    zox_setv(e, Scale1, scale);
    //zox_setv(e, Scale3, scale);
    zox_setv(e, LayoutSize, size);
    ui3_root_spawned(e);    // its children 3D this frame, before its components land (deferred: ui/fun/prefab3.c)
    return e;
}

// over its owner's head, trail_offset metres up; it's deleted with it (UIHolderLink)
static void canvas3_follow(ecs* world, entity e, entity owner, float trail_offset) {
    if (!owner) {
        return;
    }
    zox_link(world, e, UIHolderLink, owner);
    zox_link(world, e, FollowTargetLink, owner);
    zox_setv(e, UITrail, ((float3) { 0, trail_offset, 0 }));
}
