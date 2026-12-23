// tst: zixel_play, a new game's player stands on its hill, D (or A) held walks it downhill, space jumps it over 3 tiles high and it lands
//  - its picture faces where it walked
//  - never inside a solid tile, no errors; screenshots (zixel_play.bmp, zixel_jump.bmp)
//  - run: zox_tst_game=zixel bash bsh/tst.sh zixel_play
static double zixel_play_time;
static byte zixel_play_stage;
static float2 zixel_play_start;
static float zixel_play_ground, zixel_play_peak;
static int zixel_play_buried;
static byte zixel_play_key;

static void zixel_play_hold(ecs* world, byte key, byte held) {
    const entity keyboard = zox_get_child_by_id(world, dbg_player, zox_id(Keyboard));
    const entity e = zox_valid(keyboard) ? keyboard_get_key(world, keyboard, key) : 0;
    if (zox_valid(e)) {
        keyboard_set_key(world, e, held);
    }
}

static byte zixel_play_shot(const char* name) {
    snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path(name));
    return 0;
}

static byte zixel_play_ready(ecs* world) {
    const entity character = zox_get_link(world, dbg_player, CharacterLink);
    zox_tst_waiting = "the player to play";
    if (zox_getv(dbg_player, PlayerState) != zox_player_state_playing || !zox_valid(character) || !zox_has(character, LastPosition2)) {
        return 0;
    }
    if (!zixel_play_time) {
        zixel_play_time = zox_current_time;
    }
    const double time = zox_current_time - zixel_play_time;
    const float2 at = zox_getv(character, Position2);
    const byte grounded = zox_getv(character, Grounded);
    const entity terrain = zox_get_link(world, character, TerrainLink);
    const int2 tile = { (int) floorf(at.x / zixel_tile_scale), (int) floorf(at.y / zixel_tile_scale) };
    zixel_play_buried += chunk2_read_world_tile(world, terrain, tile) != 0;
    switch (zixel_play_stage) {
        case 0:
            zox_tst_waiting = "the player to stand";
            if (!grounded || time < 1) {
                return 0;
            }
            zixel_play_start = at;
            // downhill or flat, a step up needs a jump
            zixel_play_key = zixel_height_at(zox_getv(zox_get_parent(world, terrain), Seed), tile.x + 1) <= tile.y - 1 ? zox_key_d : zox_key_a;
            zixel_play_shot("zixel_play.bmp");
            break;
        case 1:
            zox_tst_waiting = "the walk";
            zixel_play_hold(world, zixel_play_key, 1);
            if (time < 1) {
                return 0;
            }
            zixel_play_hold(world, zixel_play_key, 0);
            break;
        case 2:
            zox_tst_waiting = "the player to stop";
            if (!grounded || time < 0.5) {
                return 0;
            }
            zixel_play_ground = zixel_play_peak = at.y;
            break;
        case 3:
            zox_tst_waiting = "the jump";
            zixel_play_hold(world, zox_key_space, 1);
            zixel_play_peak = float_max(zixel_play_peak, at.y);
            if (zox_getv(character, Velocity2D).y > 0 || time < 0.25) {
                return 0;
            }
            zixel_play_hold(world, zox_key_space, 0);
            zixel_play_shot("zixel_jump.bmp");
            break;
        case 4:
            zox_tst_waiting = "the landing";
            return grounded && !zox_screenshot_request[0] && time > 0.2;
    }
    zixel_play_stage++;
    zixel_play_time = zox_current_time;
    return 0;
}

static void zixel_play_check(ecs* world) {
    const float2 at = zox_getv(zox_get_link(world, dbg_player, CharacterLink), Position2);
    const float walked = zixel_play_key == zox_key_d ? at.x - zixel_play_start.x : zixel_play_start.x - at.x;
    zox_tst_check(walked > 0.1f, "%s walked it [%f]", zixel_play_key == zox_key_d ? "D" : "A", walked);
    zox_tst_check(zox_getv(zox_get_link(world, dbg_player, CharacterLink), FlipX) == (zixel_play_key == zox_key_a), "its picture faces the other way");
    const float jumped = (zixel_play_peak - zixel_play_ground) / zixel_tile_scale;
    zox_tst_check(jumped > 3 && jumped < 3.6f, "it jumped [%f] tiles", jumped);
    zox_tst_check(float_abs(at.y - zixel_play_ground) < 0.01f, "it landed at [%f], not [%f]", at.y, zixel_play_ground);
    zox_tst_check(!zixel_play_buried, "it was inside a tile for [%i] frames", zixel_play_buried);
    const uint errors = zox_log_errors_count - zox_tst_errors_start;
    zox_tst_check(!errors, "[%u] errors logged", errors);
}
