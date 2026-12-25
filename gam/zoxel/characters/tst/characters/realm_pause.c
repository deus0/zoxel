// tst: realm_pause, pausing the game stops its realm's clock and all in it (timing/sys/clock.c, games game_state_realm_clock)
//  - the game paused (Start, its GameStateTarget); the frame after (its clocks stopped), the character's lifted into
//    the air over whatever is above it and pushed sideways
//  - paused, for 10 frames: the realm's ClockScale 0, the terrain's and the character's ClockDelta 0, the character
//    where it was (no fall, no slide), no npc moved (their ai and physics on the realm's clock)
//  - resumed: once its own clock ran 0.3s it fell, its rotation a number
//  - resumed, the pause's blur and vignette eased back (2.5s), the screen's middle shows the world, not black
//  - waits on the clocks, frames and lerps, not the wall clock (a loaded machine took seconds a frame)
//  - run: bash bsh/tst.sh realm_pause
#define zox_tst_rp_paused_frames 10
#define zox_tst_rp_fall_seconds 0.3
#define zox_tst_rp_bright_min 40      // black was 14 to 26 (the pause's vignette and blur), the world 55 to 72
#define zox_tst_rp_npcs_max 64
int zox_tst_rp_stage = 0;
int zox_tst_rp_frames = 0;
double zox_tst_rp_clock = 0;    // the character's ClockTime as it resumed
float3 zox_tst_rp_at;
entity zox_tst_rp_npcs[zox_tst_rp_npcs_max];
float3 zox_tst_rp_npc_at[zox_tst_rp_npcs_max];
int zox_tst_rp_npcs_count = 0;
float zox_tst_rp_npc_moved = -1;    // the most an npc moved paused
byte zox_tst_rp_rotation_ok = 0;     // its rotation a number after (dt 0 made it NaN: a black screen)
float zox_tst_rp_scale = -1, zox_tst_rp_terrain_delta = -1, zox_tst_rp_delta = -1, zox_tst_rp_moved = -1, zox_tst_rp_fell = -1;
float zox_tst_rp_blur = -1, zox_tst_rp_vignette = -1;
extern char zox_screenshot_request[256];

#define zox_tst_rp_next(stage) { zox_tst_rp_stage = stage; zox_tst_rp_frames = 0; return 0; }

// blocks to lift a character so nothing within 32 blocks over its middle holds it: 4 over the highest solid
static inline int zox_tst_rp_lift(ecs* world, entity terrain, float3 p, float scale) {
    const int3 at = { floorf(p.x / scale), floorf(p.y / scale), floorf(p.z / scale) };
    for (int y = at.y + 32; y >= at.y; y--) {
        if (terrain_voxel_at(world, terrain, (int3) { at.x, y, at.z }) > 0) {
            return y - at.y + 1 + 4;
        }
    }
    return 4;
}

// the characters but the player's, where they are
static inline void zox_tst_rp_npcs_record(ecs* world, entity character) {
    ecs_iter_t it = ecs_each_id(world, zox_id(Character));
    while (ecs_each_next(&it)) {
        for (int j = 0; j < it.count && zox_tst_rp_npcs_count < zox_tst_rp_npcs_max; j++) {
            if (it.entities[j] != character && zox_has(it.entities[j], Position3D)) {
                zox_tst_rp_npcs[zox_tst_rp_npcs_count] = it.entities[j];
                zox_tst_rp_npc_at[zox_tst_rp_npcs_count++] = zox_getv(it.entities[j], Position3D);
            }
        }
    }
}

static inline float zox_tst_rp_npcs_moved(ecs* world) {
    float moved = 0;
    for (int j = 0; j < zox_tst_rp_npcs_count; j++) {
        if (zox_valid(zox_tst_rp_npcs[j])) {
            moved = float_max(moved, float3_distance(zox_getv(zox_tst_rp_npcs[j], Position3D), zox_tst_rp_npc_at[j]));
        }
    }
    return moved;
}

byte zox_tst_realm_pause_ready(ecs* world) {
    if (!zox_tst_player_spawn_ready(world)) {
        return 0;
    }
    const entity player = zox_players[0];
    const entity game = zox_get_link(world, player, GameLink);
    const entity character = zox_tst_player_character(world);
    const entity terrain = zox_get_link(world, character, TerrainLink);
    const entity realm = zox_get_link(world, game, RealmLink);
    const entity camera = zox_get_link(world, player, CameraLink);
    zox_tst_rp_frames++;
    switch (zox_tst_rp_stage) {
        case 0:
            zox_setv(game, GameStateTarget, zox_game_state_paused);
            zox_tst_rp_next(1);
        case 1:
            zox_tst_waiting = "the game paused";
            zox_tst_progress(1000);
            if (zox_getv(game, GameState) != zox_game_state_paused) {
                return 0;
            }
            zox_tst_rp_next(2);
        case 2: {
            // the frame after: the realm's scale 0 reached its clocks (clock_system), lifted where it would fall
            const float block = zox_getv(terrain, BlockScale);
            float3 p = zox_getv(character, Position3D);
            p.y += zox_tst_rp_lift(world, terrain, p, block) * block;
            zox_setv(character, Position3D, p);
            zox_setv(character, Velocity3D, ((float3) { 2 * block, 0, 0 }));
            zox_tst_rp_at = p;
            zox_tst_rp_npcs_record(world, character);
            zox_tst_rp_next(3);
        }
        case 3:
            // frames paused: any would move it with its clock running
            zox_tst_waiting = "frames paused";
            zox_tst_progress(3000 + zox_tst_rp_frames);
            if (zox_tst_rp_frames < zox_tst_rp_paused_frames) {
                return 0;
            }
            zox_tst_rp_scale = zox_getv(realm, ClockScale);
            zox_tst_rp_terrain_delta = zox_getv(terrain, ClockDelta);
            zox_tst_rp_delta = zox_getv(character, ClockDelta);
            zox_tst_rp_moved = float3_distance(zox_getv(character, Position3D), zox_tst_rp_at);
            zox_tst_rp_npc_moved = zox_tst_rp_npcs_moved(world);
            zox_tst_rp_at = zox_getv(character, Position3D);
            zox_tst_rp_clock = zox_getv(character, ClockTime);
            zox_setv(game, GameStateTarget, zox_game_state_playing);
            zox_tst_rp_next(4);
        case 4: {
            // its own clock ran: it fell (a 100 frame cap: a clock that never runs again, the check says)
            zox_tst_waiting = "resumed, the character's clock to run";
            const double ran = zox_getv(character, ClockTime) - zox_tst_rp_clock;
            zox_tst_progress(4000 + ran * 100 + zox_tst_rp_frames);
            if (ran < zox_tst_rp_fall_seconds && zox_tst_rp_frames < 100) {
                return 0;
            }
            zox_tst_rp_fell = zox_tst_rp_at.y - zox_getv(character, Position3D).y;
            const float4 r = zox_getv(character, Rotation3D);
            zox_tst_rp_rotation_ok = isfinite(r.x) && isfinite(r.y) && isfinite(r.z) && isfinite(r.w);
            zox_tst_rp_next(5);
        }
        case 5: {
            // the pause's blur and vignette eased back (camera_player_state_event): what's drawn, the world
            static char waiting[128];
            zox_tst_rp_blur = zox_getv(camera, CameraBlur);
            zox_tst_rp_vignette = zox_getv(camera, CameraVignette);
            snprintf(waiting, sizeof(waiting), "resumed, the camera's blur [%.2f] and vignette [%.2f] to ease back to [%.2f] [%.2f]",
                zox_tst_rp_blur, zox_tst_rp_vignette, game_blur, game_vignette);
            zox_tst_waiting = waiting;
            zox_tst_progress(5000 + zox_tst_rp_blur * 100 + zox_tst_rp_vignette * 100);
            if (zox_getv(player, PlayerState) != zox_player_state_playing || fabsf(zox_tst_rp_blur - game_blur) > 0.001f ||
                fabsf(zox_tst_rp_vignette - game_vignette) > 0.001f)
            {
                return 0;
            }
            snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path("realm_pause.bmp"));
            zox_tst_rp_next(6);
        }
        case 6:
            zox_tst_waiting = "the screenshot after resuming";
            return !zox_screenshot_request[0];
    }
    return 1;
}

void zox_tst_realm_pause_check(ecs* world) {
    (void) world;
    zox_log("[tst] realm_pause: paused the realm's scale [%.2f], the terrain's delta [%.4f], the character's [%.4f], it moved [%.4f]; resumed it fell [%.3f]",
        zox_tst_rp_scale, zox_tst_rp_terrain_delta, zox_tst_rp_delta, zox_tst_rp_moved, zox_tst_rp_fell);
    zox_tst_check(zox_tst_rp_scale == 0, "paused, the realm's clock scale is [%.2f], not 0", zox_tst_rp_scale);
    zox_tst_check(zox_tst_rp_terrain_delta == 0, "paused, the terrain's clock moved [%.4f]", zox_tst_rp_terrain_delta);
    zox_tst_check(zox_tst_rp_delta == 0, "paused, the character's clock moved [%.4f]", zox_tst_rp_delta);
    zox_tst_check(zox_tst_rp_moved >= 0 && zox_tst_rp_moved < 0.001f, "paused, the character moved [%.4f] in [%i] frames",
        zox_tst_rp_moved, zox_tst_rp_paused_frames);
    zox_log("[tst] realm_pause: [%i] npcs, the most one moved paused [%.4f]", zox_tst_rp_npcs_count, zox_tst_rp_npc_moved);
    zox_tst_check(zox_tst_rp_npc_moved < 0.001f, "paused, an npc moved [%.4f]", zox_tst_rp_npc_moved);
    zox_tst_check(zox_tst_rp_fell > 0.01f, "resumed, the character didn't fall [%.3f] in [%.1fs] of its clock",
        zox_tst_rp_fell, zox_tst_rp_fall_seconds);
    zox_tst_check(zox_tst_rp_rotation_ok, "resumed, the character's rotation isn't a number (NaN)");
    // the middle half of the screen after resuming: its average brightness (the world was black, the hud drawn)
    int2 size;
    byte* pixels = zox_load_bmp(zox_tst_path("realm_pause.bmp"), &size);
    zox_tst_check(pixels != NULL, "no screenshot after resuming");
    if (pixels) {
        double sum = 0;
        int count = 0;
        for (int y = size.y / 4; y < size.y * 3 / 4; y++)
        for (int x = size.x / 4; x < size.x * 3 / 4; x++) {
            const byte* p = zox_tst_pixel(pixels, size, x, y);
            sum += (p[0] + p[1] + p[2]) / 3.0;
            count++;
        }
        const double brightness = count ? sum / count : 0;
        zox_log("[tst] [metric] realm_pause: the screen's middle after resuming [%.1f] bright", brightness);
        zox_tst_check(brightness > zox_tst_rp_bright_min, "resumed, the screen's middle is black [%.1f], blur [%.2f] vignette [%.2f]",
            brightness, zox_tst_rp_blur, zox_tst_rp_vignette);
        free(pixels);
    }
}

void zox_tsts_realm_pause(ecs* world) {
    zox_tst_add("realm_pause", zox_tst_realm_pause_ready, zox_tst_realm_pause_check, 90);
    // game flow, failing (doc/todo/bugs.md, Game tests to reduce): a game test till its check has a minimal test
    zox_tst_set_game("realm_pause");
}
