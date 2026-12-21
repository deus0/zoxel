entity zox_dbg_realm;

entity test_spawn_realm(ecs* world) {
    if (zox_dbg_realm) {
        zox_delete(zox_dbg_realm);
        zox_dbg_realm = 0;
        return 0;
    }
    lint seed = 666;
    zox_dbg_realm = spawn_realm(
        world,
        local_game,
        seed);
    realm_generate_start(world, zox_dbg_realm);
    return zox_dbg_realm;
}