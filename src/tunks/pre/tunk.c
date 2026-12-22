// TODO: Add quadtree data and chunk2 tag
entity spawn_prefab_tunk(ecs *world, entity prefab) {
    zox_prefab_child(prefab);
    zox_prefab_name("tunk2");
    zox_add(e, Tunk);
    zox_add(e, StreamedChunk);
    zox_setv(e, GenerateCounter, 0);
    zox_setv(e, TunkLod, 0);
    zox_setv(e, SimulationLod, 0);
    zox_setv(e, RenderDistance, 0);
    zox_setv(e, Chunk3Stack, 0);
    zox_setv(e, Chunk3Stacked, 0);
    // Maps
    zox_setv(e, HeightMap, 0);
    zox_setv(e, TunkMapColors, 0);
    return e;
}
