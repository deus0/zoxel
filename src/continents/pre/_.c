entity prefab_continent;

void zox_prefabs_continents(ecs* world) {
    zox_prefab();
    zox_prefab_name("continent");
    zox_add(e, Continent);
    zox_setv(e, ContinentPosition, int2_zero);
    zox_setv(e, Seed, 0);
    zox_setv(e, GenerateCounter, 0);
    zox_setv(e, SimulationLod, region_lod_none);    // by its distance in continents, as a region's in regions
    prefab_continent = e;
}
