// tst: game_states, real game state transitions over a minimal realm, without streaming terrain or app observers
//  - load, pause, resume and end transitions each fire once, with LastGameState and the realm clock paused/restarted
//  - run: bash bsh/tst.sh game_states --module games
#define zox_tst_gs_max 32
static byte zox_tst_gs_states[zox_tst_gs_max];
static byte zox_tst_gs_lasts[zox_tst_gs_max];
static int zox_tst_gs_count = 0;
static float zox_tst_gs_paused_scale = -1;
static entity zox_tst_gs_game;
static entity zox_tst_gs_realm;
static entity zox_tst_gs_terrain;

static byte zox_tst_game_states_ready(ecs* world) {
    static int phase;
    static byte seen = 255;
    zox_tst_progress(phase * 100 + zox_tst_gs_count);
    if (!zox_tst_gs_game) {
        zox_tst_gs_terrain = zox_new();
        zox_tst_gs_realm = zox_new();
        zox_setv(zox_tst_gs_realm, ClockScale, 1);
        zox_setv(zox_tst_gs_realm, GenerateRealm, 0);
        zox_set_link(world, zox_tst_gs_realm, TerrainLink, zox_tst_gs_terrain);
        zox_tst_gs_game = zox_new();
        zox_add(zox_tst_gs_game, Game);
        zox_setv(zox_tst_gs_game, LastGameState, zox_game_none);
        zox_setv(zox_tst_gs_game, GameState, zox_game_boot);
        zox_setv(zox_tst_gs_game, GameStateTarget, zox_game_boot);
        zox_setv(zox_tst_gs_game, GameStateWait, 0);
        zox_setv(zox_tst_gs_game, GameStateTime, zox_current_time);
        zox_set_link(world, zox_tst_gs_game, RealmLink, zox_tst_gs_realm);
        zox_add(zox_tst_gs_game, Dirty);
        return 0;
    }
    const entity game = zox_tst_gs_game;
    const entity realm = zox_tst_gs_realm;
    const byte state = zox_getv(game, GameState);
    if (state != seen && zox_tst_gs_count < zox_tst_gs_max) {
        zox_tst_gs_states[zox_tst_gs_count] = state;
        zox_tst_gs_lasts[zox_tst_gs_count++] = zox_getv(game, LastGameState);
        seen = state;
    }
    zox_tst_waiting = "the minimal game's next state";
    if (zox_getv(game, GameStateTarget) == zox_game_load_fading) {
        zox_setv(game, GameStateTime, zox_current_time - 3);
    } else if (state == zox_game_loading_realm) {
        zox_setv(realm, GenerateRealm, 0);
    }
    if (phase == 0 && state == zox_game_boot) {
        zox_setv(game, GameStateTarget, zox_game_load_start);
        phase = 1;
    } else if (phase == 1 && state == zox_game_load_end) {
        zox_setv(game, GameStateTarget, zox_game_state_playing);
        phase = 2;
    } else if (phase == 2 && state == zox_game_state_playing) {
        zox_setv(game, GameStateTarget, zox_game_state_paused);
        phase = 3;
    } else if (phase == 3 && state == zox_game_state_paused) {
        zox_tst_gs_paused_scale = zox_getv(realm, ClockScale);
        zox_setv(game, GameStateTarget, zox_game_state_playing);
        phase = 4;
    } else if (phase == 4 && state == zox_game_state_playing) {
        zox_tst_check(zox_getv(realm, ClockScale) == 1, "playing again didn't restart the realm clock");
        zox_setv(game, GameStateTarget, zox_game_state_the_end);
        phase = 5;
    } else if (phase == 5 && state == zox_game_none) {
        zox_delete(game);
        zox_delete(zox_tst_gs_terrain);
        zox_tst_gs_game = 0;
        return 1;
    }
    return 0;
}

static void zox_tst_game_states_check(ecs* world) {
    (void) world;
    const byte expected[] = {
        zox_game_boot, zox_game_load_start, zox_game_load_fading, zox_game_load_faded, zox_game_loading_realm,
        zox_game_terrain_spawn, zox_game_loading_terrain, zox_game_load_end, zox_game_state_playing,
        zox_game_state_paused, zox_game_state_playing, zox_game_state_the_end, zox_game_state_the_clean, zox_game_none,
    };
    const int expected_count = sizeof(expected) / sizeof(expected[0]);
    char text[256] = "";
    for (int i = 0; i < zox_tst_gs_count; i++) {
        char number[8];
        snprintf(number, sizeof(number), "%s%i", i ? " " : "", zox_tst_gs_states[i]);
        strncat(text, number, sizeof(text) - strlen(text) - 1);
    }
    zox_log("[tst] game_states: [%i] changes [%s]", zox_tst_gs_count, text);
    zox_tst_check(zox_tst_gs_count == expected_count, "[%i] state changes, expected [%i]", zox_tst_gs_count, expected_count);
    for (int i = 0; i < zox_tst_gs_count && i < expected_count; i++) {
        zox_tst_check(zox_tst_gs_states[i] == expected[i], "change [%i] is state [%i], expected [%i]", i, zox_tst_gs_states[i], expected[i]);
        if (i > 0) {
            zox_tst_check(zox_tst_gs_lasts[i] == zox_tst_gs_states[i - 1], "change [%i]'s last state is [%i], not [%i]",
                i, zox_tst_gs_lasts[i], zox_tst_gs_states[i - 1]);
        }
    }
    zox_tst_check(zox_tst_gs_paused_scale == 0, "paused, the realm's clock scale is [%.2f], not 0", zox_tst_gs_paused_scale);
}

void zox_tsts_game_states(ecs* world) {
    zox_tst_add("game_states", zox_tst_game_states_ready, zox_tst_game_states_check, 10);
    zox_tst_set_setup("game_states", NULL, 1);
}
