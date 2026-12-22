entity prefab_cave_worm;

entity spawn_prefab_cave_worm(ecs* world) {
    zox_prefab();
    zox_add(e, CaveWorm);
    zox_add(e, CaveSegments);
    return e;
}

void zox_prefabs_caves(ecs* world) {
    prefab_cave_worm = spawn_prefab_cave_worm(world);
}
