// Npcs despawn where they are, not where they spawned (doc: homes, spawn.c)
//  - npc_despawn_system: an npc whose chunk is past the spawn distance, or unloaded, is removed, wherever its home is
//  - terrain_characters_despawn_system: a home chunk leaving the zone only readies itself to spawn again, its npcs
//    still out walking near the player stay, when it's back it spawns the ones gone (by NpcHome)
void terrain_characters_despawn_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(NpcSpawnZoneDirty);
    zox_sys_in(NpcSpawnZone);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(NpcSpawnZoneDirty, dirty);
        zox_sys_i(NpcSpawnZone, active);
        if (dirty->value != zox_dirty_active || active->value) {
            continue;
        }
        zox_remove(e, CharactersSpawned);
    }
    zox_sys_on_end();
} zoxd_system(terrain_characters_despawn_system);

// a home's npc with no chunk loaded where it stands: its chunk unloaded under it (its ChunkLink went with it), past
//  every spawn distance
//  - kept, it stood frozen (movement locked) till its home unloaded (tst stream_npcs, under load)
//  - its home: the chunk of the ground it spawned on, the block under its HomePosition (it stands a block over, which
//    can be the chunk above)
//  - a new npc stands in its loaded home chunk; one of no home (spawned by hand, in a void) waits to be placed
static inline byte npc_chunk_unloaded(ecs* world, entity e) {
    const entity terrain = zox_get_link(world, e, TerrainLink);
    if (!zox_valid(terrain) || !zox_has(e, HomePosition)) {
        return 0;
    }
    const float scale = zox_getv(terrain, BlockScale);
    byte3 local;
    if (terrain_chunk_local(world, terrain, real_position_to_block_position(zox_getv(e, Position3D), scale), &local)) {
        return 0;
    }
    int3 ground = real_position_to_block_position(zox_getv(e, HomePosition), scale);
    ground.y--;
    const entity home = terrain_chunk_local(world, terrain, ground, &local);
    if (!home) {
        return 0;
    }
    zox_each_link(world, home, ChunkCharacters, npc) {
        if (npc == e) {
            return 1;
        }
    }
    return 0;
}

void npc_despawn_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        if (zox_has(e, MeshFadeOut)) {
            continue;   // leaving
        }
        const entity chunk = zox_get_link(world, e, ChunkLink);
        if (!zox_valid(chunk)) {
            if (npc_chunk_unloaded(world, e)) {
                npc_despawn(world, e);
            }
            continue;   // else not placed in a chunk yet
        }
        const byte hidden = zox_has(chunk, RenderDistance) && zox_getv(chunk, RenderDistance) > terrain_lod_near;
        if (zox_has(e, Invisible) && zox_getv(e, Invisible) != hidden) {
            set_entity_render_disabled(world, e, hidden);
            if (!hidden) {
                mesh_fade_in(world, e);     // near again: faded in
            }
        }
        // past the spawn distance and its margin (can_spawn.c), by distance: a near chunk still settling its
        //  lods has no spawn zone yet, an npc walking into it stays
        if (!zox_has(chunk, RenderDistance) || zox_getv(chunk, RenderDistance) <= character_spawn_distance + 1) {
            continue;
        }
        npc_despawn(world, e);
    }
    zox_sys_on_end();
} zoxd_system(npc_despawn_system);
