// tst: player_spawn_gate, the real character-spawn system waits for terrain's near-chunk loading gate
static byte zox_tst_player_spawn_gate_ready(ecs* world) {
    const entity realm = zox_new();
    const entity terrain = zox_new();
    zox_add(terrain, Terrain);
    zox_add(terrain, Loading);
    zox_set_parent_non_fragment(world, terrain, realm);
    const entity game = zox_new();
    zox_set_link(world, game, RealmLink, realm);
    const entity player = zox_new();
    zox_set_parent(world, player, game);
    zox_setv(player, PlayerState, zox_player_state_starting);
    zox_setv(player, PlayerStateDirty, zox_dirty_end);
    zox_run(world, zox_id(player_begin_system));
    zox_tst_check(!zox_valid(zox_get_link(world, player, CharacterLink)), "the player character spawned while near chunks were still loading");
    zox_tst_check(zox_getv(player, PlayerState) == zox_player_state_starting, "the player left its starting state before near chunks were visible");
    zox_delete(game);
    zox_delete(realm);
    return 1;
}

static void zox_tst_player_spawn_gate_check(ecs* world) {
    (void) world;
}

void zox_tsts_player_spawn_gate(ecs* world) {
    (void) world;
    zox_tst_add("player_spawn_gate", zox_tst_player_spawn_gate_ready, zox_tst_player_spawn_gate_check, 10);
    zox_tst_set_setup("player_spawn_gate", NULL, 1);
}
