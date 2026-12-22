// a home in its town: its floor height (the ground under it is levelled to it), facing its door to the town's middle
entity spawn_home(ecs* world, entity prefab, entity parent, lint seed, int2 position, byte2 size, byte floor, byte facing) {
    zox_instance(prefab);
    {
        char name[64];
        sprintf(name, "home_%ix%i", position.x, position.y);
        zox_name(name);
    }
    zox_set_parent(world, e, parent);
    zox_set(e, Seed, { seed });
    char name[64];
    set_ZoxName(world, e, generate_name(seed, name));   // on its sign (build_home_sign)
    zox_set(e, BlockPosition2, { position });
    zox_set(e, HomeSize, { size });
    const byte type = home_type_for(seed, size, facing);
    zox_setv(e, HomeStyle, type);
    zox_setv(e, HomeFloor, floor);
    zox_setv(e, HomeFacing, facing);
    zox_setv(e, HomeHeight, home_height_of(type));
    return e;
}

// the way a home at position faces to look at a point (its door towards it, along the axis it's farther on)
static inline byte home_facing_to(int2 position, int2 to) {
    const int dx = to.x - position.x, dz = to.y - position.y;
    if (abs(dz) >= abs(dx)) {
        return dz >= 0 ? 0 : 2;
    }
    return dx >= 0 ? 1 : 3;
}
