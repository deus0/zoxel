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

// over its owner's head, at its place in the pile there (overhead_*, trail_system): its child, so it's deleted and hidden with it, faded out as it dies (eve)
//  - it follows it (trail_system), not turned or scaled with it (DisableParentTransform); a local scale, unread, only so
//    it isn't a root of its own too (transform3_children_system), its elements placed from two threads. Not a local
//    position: layout3_system lays out no canvas with one (tst ui_bars)
void canvas3_follow(ecs* world, entity e, entity owner, byte place) {
    if (!owner) {
        return;
    }
    zox_set_parent(world, e, owner);
    zox_add(e, DisableParentTransform);
    zox_setv(e, LocalScale1, 1);
    zox_link(world, e, FollowTargetLink, owner);
    zox_setv(e, UITrail, float3_zero);
    zox_setv(e, TrailStack, place);
}
