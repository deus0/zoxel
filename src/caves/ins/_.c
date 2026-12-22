entity spawn_cave_worm(ecs* world, entity prefab, entity region, const CaveSegments* segments, byte mouth) {
    zox_instance(prefab);
    zox_set_parent(world, e, region);
    zox_set_ptr(e, CaveSegments, *segments);
    if (mouth) {
        zox_add(e, CaveMouth);
    }
    return e;
}
