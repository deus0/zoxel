zox_tag(CharactersSpawned);
zoxc_byte(CharactersEverSpawned);
zoxc_byte(NpcSpawnZone);
zoxc_dirty(NpcSpawnZone);   // it changed: spawns wait till it settles, a chunk leaving it readies to spawn again
zox_tag(ChunkCharacters);  // links a terrain chunk to the npcs it spawned, their home
zoxc_arrayd(PopulationMap, byte);  // a region's npc density a chunk column, 0 to 255 (sys/population.c)
zox_tag(GeneratePopulation);    // a region's PopulationMap to make (sys/population.c), its work as it starts generating
zoxc_byte(NpcHome);         // an npc's index in its home chunk's spawns, it comes back as itself
zox_tag(NpcKept);           // streaming leaves it be, its home doesn't spawn it again (fun/kept.c): a pal
zoxc_int3(HomeChunk);       // a kept one's home chunk's place

// streamed out: faded out, deleted once hidden (DestroyInTime), not popped out (rendering/sys/mesh_fade.c)
static inline void npc_despawn(ecs* world, entity e) {
    if (zox_has(e, MeshFadeOut)) {
        return;
    }
    mesh_fade_out(world, e);
    zox_set(e, DestroyInTime, { mesh_fade_time });
}

// Npcs are deleted with the chunk that spawned them (their home), when it unloads
void on_unlink_ChunkCharacters(ecs* world, entity chunk, entity npc) {
    if (!zox_valid(chunk) && zox_valid(npc) && !zox_has(npc, NpcKept)) {
        npc_despawn(world, npc);
    }
}

// its settings, each its own tag (a setting's observer finds it by it, not its name)
zox_tag(SettingNpcSpawn);
zox_tag(SettingNpcRange);
zox_tag(SettingNoNpcs);

void zox_components_characters3_terrain(ecs* world) {
    zoxd_tag(SettingNpcSpawn);
    zoxd_tag(SettingNpcRange);
    zoxd_tag(SettingNoNpcs);

    zoxd_tag(CharactersSpawned);
    zoxd_byte(CharactersEverSpawned);
    zoxd_byte(NpcSpawnZone);
    zoxd_dirty(NpcSpawnZone);
    zoxd_nf_links(ChunkCharacters);
    zoxd_arrayd(PopulationMap);
    zoxd_tag_event(GeneratePopulation);
    zoxd_byte(NpcHome);
    zoxd_tag(NpcKept);
    zoxd_int3(HomeChunk);
    zox_add(zox_id(NpcHome), Saved);
    zox_add(zox_id(HomeChunk), Saved);
    zox_on_unlink(on_unlink_ChunkCharacters, ChunkCharacters);
}
