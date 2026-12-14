// hook to spawning
entity spawn_character3_npc(
    ecs* world,
    entity prefab,
    entity realm,
    entity terrain,
    lint seed,
    byte render_distance,
    byte render_disabled,
    float3 position,
    float4 rotation,
    const char* name)
{
    // a villager its own name, from its seed (its kind's name was every villager's: two near looked one label twice)
    char named[64];
    if (!name && zox_has(prefab, Villager)) {
        name = generate_name((uint) seed, named);
    }
    entity e = spawn_character3(
        world,
        prefab,
        realm,
        terrain,
        seed,
        render_distance,
        render_disabled,
        position,
        rotation,
        name);
    // streamed in: faded in (rendering/sys/mesh_fade.c), out as it despawns (npc_despawn_system)
    mesh_fade_in(world, e);
    if (zox_rand() % 100 <= 6) {
        zox_setv(e, DefaultBehaviour, zox_behaviour_idle);
    }
    if (zox_rand() % 100 <= 14) {
        zox_add(e, Coward);
    }
    return e;
}
