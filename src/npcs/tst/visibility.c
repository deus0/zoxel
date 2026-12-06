// tst: npc_far_hidden, NPCs past the near distance hide instead of drawing at lod 0, and show again when near
//  - one NPC and chunk, direct visibility system runs, no terrain generation
//  - run: bash bsh/tst.sh npc_far_hidden
static byte zox_tst_npc_far_hidden_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_npc_far_hidden_check(ecs* world) {
    const byte old_spawn_distance = character_spawn_distance;
    character_spawn_distance = 8;
    const entity realm = zox_new();
    const entity terrain = zox_new();
    zox_set_parent(world, terrain, realm);
    const entity chunk = zox_new();
    zox_set_parent(world, chunk, terrain);
    const entity npc = zox_new();
    zox_add(npc, Npc);
    zox_add(npc, Character);
    zox_setv(npc, RenderDisabled, 0);
    zox_set_parent(world, npc, chunk);
    zox_set_link(world, npc, ChunkLink, chunk);
    zox_setv(chunk, RenderDistance, terrain_lod_near);
    zox_run(world, zox_id(npc_despawn_system));
    zox_tst_check(zox_valid(npc) && !zox_getv(npc, RenderDisabled), "an NPC at the near boundary is hidden");
    zox_setv(chunk, RenderDistance, terrain_lod_near + 1);
    zox_run(world, zox_id(npc_despawn_system));
    zox_tst_check(zox_valid(npc) && zox_getv(npc, RenderDisabled), "an NPC past the near distance still draws at lod 0");
    zox_setv(chunk, RenderDistance, terrain_lod_near);
    zox_run(world, zox_id(npc_despawn_system));
    zox_tst_check(zox_valid(npc) && !zox_getv(npc, RenderDisabled), "the NPC stayed hidden after returning near");
    character_spawn_distance = old_spawn_distance;
    zox_delete(realm);
}
