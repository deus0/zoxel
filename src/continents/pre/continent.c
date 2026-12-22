entity prefab_continent;

entity spawn_prefab_continent(ecs* world) {
    zox_prefab();
    zox_prefab_name("continent");
    zox_add(e, Continent);
    zox_setv(e, ContinentPosition, int2_zero);
    zox_setv(e, Seed, 0);
    zox_setv(e, GenerateCounter, 0);
    zox_setv(e, SimulationLod, region_lod_none);    // by its distance in continents, as a region's in regions
    zox_set(e, LandMap, { 0 });
    zox_set(e, UpliftMap, { 0 });
    zox_set(e, TemperatureMap, { 0 });
    zox_set(e, HumidityMap, { 0 });
    return e;
}
