entity spawn_continent(ecs* world, entity prefab, entity terrain, lint seed, int2 position) {
    zox_instance(prefab);
    zox_set_parent(world, e, terrain);
    {
        char name[64];
        sprintf(name, "continent_%ix%i", position.x, position.y);
        zox_name(name);
    }
    zox_setv(e, Seed, seed);
    zox_setv(e, ContinentPosition, position);
    return e;
}
