entity spawn_prefab_region(ecs* world) {
    zox_prefab();
    zox_add(e, Region);
    zox_set(e, RegionPosition, { int2_zero });
    zox_set(e, GenerateCounter, { 0 });
    zox_set(e, RegionPosition, { int2_zero });
    zox_set(e, RegionSize, { int2_zero });
    zox_set(e, BlockPosition2, { int2_zero });
    zox_set(e, BlockSize2, { int2_zero });
    // simulated coarser the further it is (fun/lods.c)
    zox_setv(e, SimulationLod, region_lod_none);
    return e;
}
