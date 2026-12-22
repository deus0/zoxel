entity spawn_plate(ecs* world, entity prefab, entity continent, float2 position, float2 drift, byte height) {
    zox_instance(prefab);
    zox_set_parent(world, e, continent);
    zox_setv(e, PlatePosition, position);
    zox_setv(e, PlateDrift, drift);
    zox_setv(e, PlateHeight, height);
    return e;
}
