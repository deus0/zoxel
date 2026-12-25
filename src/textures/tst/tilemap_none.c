// tst: tilemap_none, a tilemap with no textures is done, not tried again each frame with an error (zeland, 2026-12-26)
//  - asked for, then tilemap_generation_system run by itself
//  - run: bash bsh/tst.sh tilemap_none
static byte zox_tst_tilemap_none_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_tilemap_none_check(ecs* world) {
    zox_instance(prefab_tilemap);
    generate_begin(world, e, zox_id(GenerateTilemap));
    const uint errors = zox_log_errors_count;
    zox_run(world, zox_id(tilemap_generation_system));
    zox_tst_check(!zox_has(e, GenerateTilemap) && !texture_generating(world, e), "a tilemap of no textures is still asked for");
    zox_tst_check(zox_log_errors_count == errors, "it logged an error");
    zox_delete(e);
}
