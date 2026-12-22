entity prefab_plate;

entity spawn_prefab_plate(ecs* world) {
    zox_prefab();
    zox_prefab_name("plate");
    zox_add(e, LandPlate);
    zox_setv(e, PlatePosition, float2_zero);
    zox_setv(e, PlateDrift, float2_zero);
    zox_setv(e, PlateHeight, 0);
    return e;
}
