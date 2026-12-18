entity spawn_realm(
    ecs* world,
    entity game,
    lint seed)
{
    zox_instance(prefab_realm);
    // named by its seed, the same each session: its definitions' paths (realm_42.Health) are saved (saves)
    char name[32];
    snprintf(name, sizeof(name), "realm_%lld", (long long) seed);
    zox_set_persistent_name(world, e, name);
    zox_setv(e, Seed, seed);
#ifdef zox_tests
    // a test on a random world that fails runs again on it: zox_tst_seed=<seed> bash bsh/tst.sh <name>
    zox_log("[tst] world seed [%lld]", (long long) seed);
#endif
    set_noise_seed(seed);
    zox_link(world, game, RealmLink, e);
    zox_link_game(world, e, game);
    local_realm = e;
    return e;
}
