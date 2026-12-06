// tst: character_model_seed, a character's model variant comes from its seed, not the thread's last random state
//  - a two-variant model group and repeated character spawns, no terrain or game flow
//  - run: bash bsh/tst.sh character_model_seed
static byte zox_tst_character_model_seed_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_character_model_seed_check(ecs* world) {
    const entity realm = zox_new();
    const entity group = zox_new();
    zox_add(group, ModelGroup);
    zox_set_parent_non_fragment(world, group, realm);
    entity models[2];
    for (int i = 0; i < 2; i++) {
        models[i] = zox_new();
        zox_add(models[i], Model);
        zox_setv(models[i], MaxRenderDepth, 0);
        zox_set_parent_non_fragment(world, models[i], group);
    }
    const entity prefab = zox_new();
    zox_set_link(world, prefab, ModelLink, group);
    int wrong = 0;
    for (int i = 0; i < 32; i++) {
        zox_srand(i * 7919u + 1);
        const entity character = spawn_character3(world, prefab, realm, 0, 666, 0, 1, float3_zero, quaternion_identity, NULL);
        const entity picked = zox_get_link(world, character, ModelLink);
        wrong += picked != models[0];
        zox_delete(character);
    }
    zox_tst_check(!wrong, "[%i] of 32 same-seed characters picked a different model", wrong);
    zox_delete(realm);
}
