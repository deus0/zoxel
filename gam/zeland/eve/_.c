
#include "rocks.c"

// the game's state changed (its core Dirty): at boot, the start menu
void game_state_zeland(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(GameState);
    for (int i = 0; i < it->count; i++) {
        zox_sys_i(GameState, state);
        if (state->value == zox_game_boot) {
            spawn_boot_menu(world);
        }
    }
}

// once playing, its camera orbits its character (third person): spawning attached it first person to it, undone here
static inline void zeland_orbit_camera(ecs* world, entity e) {
    const entity camera = zox_get_link(world, e, CameraLink);
    const entity character = zox_get_link(world, e, CharacterLink);
    if (!zox_valid(camera) || !zox_valid(character)) {
        return;
    }
    zox_set_parent(world, camera, 0);
    zox_remove(camera, LocalPosition3D);
    zox_remove(camera, LocalRotation3D);
    zox_remove(camera, Roaming);
    zox_remove(camera, CanRoam);
    zox_set_link(world, camera, CameraTarget, character);
    zox_setv(camera, OrbitDistance, orbit_distance);
    zox_setv(camera, CameraState, zox_camera_state_third_person);
    zox_setv(camera, FieldOfView, get_camera_state_fov(zox_camera_state_third_person));
    zox_setv(camera, Euler, ((float3) { 0.35f, 0, 0 }));
    zox_setv(camera, Position3D, float3_add(zox_getv(character, Position3D), (float3) { 0, 3, 6 }));
    if (local_mouse) {
        zox_setv(local_mouse, MouseLock, 1);
    }
}

// the action button: picks up what's ahead, or puts down what's held
#define zeland_reach 0.9f       // metres from its middle; a little past its arms it takes it as it walks up
static void zeland_action(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity character = zox_get_link(world, get_input_action_player(world, it->entities[i]), CharacterLink);
        if (zox_valid(character)) {
            body_pick_or_put(world, character, zeland_reach);
        }
    }
}

// a player loading into a game: its character on the island's middle (capsules), the island's rocks, the orbit camera on it, then plays
void player_state_zeland(iter* it) {
    const float radius = 0.25f;
    const float height = 1.0f;
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(PlayerState);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(PlayerState, state);
        if (state->value == zox_player_state_play_begin) {
            zeland_orbit_camera(world, e);
        }
        if (state->value != zox_player_state_loading) {
            continue;
        }
        const entity camera = zox_get_link(world, e, CameraLink);
        const entity realm = zox_get_link(world, zox_get_parent(world, e), RealmLink);
        const entity terrain = zox_valid(realm) ? zox_get_child_by_id(world, realm, zox_id(PolyTerrain)) : 0;
        if (!zox_valid(camera) || !zox_valid(terrain)) {
            zox_loge("[zeland] no camera or poly terrain to start on");
            continue;
        }
        const PolyHeights* heights = zox_get(terrain, PolyHeights);
        const float2 size = zox_getv(terrain, Size2);
        // from the peak south (+z) to the first flat low ground (under 40% of the mountain's height, under ~18 degrees,
        //  above the sea): it faces the mountain
        const int2 cells = zox_getv(terrain, PolyCells);
        float z = size.y / 2;
        float ground = 0;
        for (; z < size.y; z += 1) {
            ground = collider_height_at(heights->value, cells, size, size.x / 2, z);
            const float3 normal = collider_height_normal(heights->value, cells, size, size.x / 2, z);
            if (ground < poly_terrain_height * 0.4f && ground > poly_terrain_sea + 1 && normal.y > 0.95f) {
                break;
            }
        }
        const float3 position = { 0, ground + height, z - size.y / 2 };
        const entity character = spawn_character3_player(world, prefab_character3, e, realm, terrain,
            zox_getv(realm, Seed), position, quaternion_identity, "zeland_player");
        zox_remove(character, DisableMovement);     // no chunks to wait for
        zox_remove(character, MovementLocks);
        zox_add(character, PlayerCharacter);
        zox_setv(character, Euler, float3_zero);
        zox_setv(character, FlyMode, 0);
        spawn_capsule_collider(world, character, radius, height, float3_zero);
        zox_setv(character, Bounds3D, ((float3) { radius, height / 2, 0.15f }));
        zox_setv(character, GenerateCharacter, 0);     // its body's made here, not from parts
        spawn_capsule_body(world, character, height, 30, (color_rgb) { 235, 130, 70 });
        zeland_rocks_scatter(world, terrain, zox_getv(realm, Seed), position);
        zox_setv(e, PlayerStateTarget, zox_player_state_play_trigger);
    }
}

// the player's state changed (its core Dirty): the ui it plays with
static void player_ui_zeland(iter* it) {
    player_state_each(it, player_state_crosshair);
    player_state_each(it, player_state_touch_ui);
}

void zox_events_zeland(ecs* world) {
    zox_on_add(game_state_zeland, [in] games.GameState, [none] games.Game, [none] core.Dirty);
    zox_on_add(player_state_zeland, [in] players.PlayerState, [none] players.Player, [none] core.Dirty);
    zox_on_add(zeland_action, [none] inputs.ActionPrimary, [none] inputs.KeyDown);
    zox_on_add(player_ui_zeland, [in] players.PlayerState, [none] players.Player, [none] core.Dirty);
}
