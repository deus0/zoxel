// tst: player_respawn, the player dies and respawns, alive and at full health
//  - waits for the player to be playing, then kills it (its health stat to 0)
//  - waits for the player to leave playing (dying), then to play again after the 16s death screen (respawn.c)
//  - its character is valid, not Dead, its health back at its max
//  - first drafted by Moss, its waits and stat names fixed
//  - run: bash bsh/tst.sh player_respawn
// tst: coop_respawn, the same for local coop's second player, the first keeps playing (bsh/tst.sh coop_respawn)
// tst: far_respawn, its bed's land streamed away, below
// tst: xr_respawn, in XR, below
byte zox_tst_respawn_stage = 0;
int zox_tst_respawn_frames = 0;
double zox_tst_respawn_time = 0;
entity zox_tst_respawn_old_character = 0;
byte zox_tst_respawn_index = 0;     // which of zox_players dies

#define zox_tst_respawn_seconds 40.0     // the death screen is 16s (player_state_system), then a spawn

void zox_tst_coop_respawn_setup() {
    zox_tst_coop_level_setup();
    zox_tst_respawn_index = 1;
}

byte zox_tst_player_respawn_ready(ecs* world) {
    if (zox_tst_respawn_stage == 0 && !zox_tst_player_spawn_ready(world)) {
        return 0;
    }
    if (zox_tst_respawn_index >= players_playing) {
        zox_tst_waiting = "the player to join";
        return 0;
    }
    const entity player = zox_players[zox_tst_respawn_index];
    const entity character = zox_get_link(world, player, CharacterLink);
    const byte state = zox_getv(player, PlayerState);
    zox_tst_respawn_frames++;
    if (zox_tst_respawn_stage == 0) {
        zox_tst_waiting = "playing";
        if (state != zox_player_state_playing || zox_tst_respawn_frames < 10) {
            return 0;
        }
        const entity health = zox_get_child_by_id(world, character, zox_id(StatHealth));
        zox_tst_check(zox_valid(health), "the player's character has no health");
        if (!zox_valid(health)) {
            return 1;
        }
        zox_setv(health, StatValue, 0);
        zox_tst_respawn_old_character = character;
        zox_tst_respawn_time = zox_current_time;
        zox_tst_respawn_stage = 1;
        return 0;
    }
    // the death screen's delay isn't the behavior under test; its state transitions and new character are
    zox_tst_respawn_fast_forward(world, player);
    zox_tst_progress(state * 1000 + (int) (zox_current_time - zox_tst_respawn_time));
    if (zox_current_time - zox_tst_respawn_time > zox_tst_respawn_seconds) {
        return 1;   // timed out, the check says where
    }
    if (zox_tst_respawn_stage == 1) {
        zox_tst_waiting = "the player to die";
        if (state == zox_player_state_playing) {
            return 0;
        }
        zox_log("[tst] the player died, state [%i] after [%.1fs]", state, zox_current_time - zox_tst_respawn_time);
        zox_tst_respawn_stage = 2;
        return 0;
    }
    zox_tst_waiting = "the player to respawn";
    return state == zox_player_state_playing && zox_valid(character) && !zox_has(character, Dead);
}

void zox_tst_player_respawn_check(ecs* world) {
    const entity player = zox_players[zox_tst_respawn_index];
    const entity character = zox_get_link(world, player, CharacterLink);
    if (zox_tst_respawn_index) {
        const entity first = zox_get_link(world, zox_players[0], CharacterLink);
        zox_tst_check(zox_getv(zox_players[0], PlayerState) == zox_player_state_playing, "the first player isn't playing");
        zox_tst_check(zox_valid(first) && !zox_has(first, Dead), "the first player's character died too");
        zox_tst_check(first != character, "both players have the same character");
    }
    zox_tst_check(zox_tst_respawn_stage == 2, "the player never died (stage [%i])", zox_tst_respawn_stage);
    zox_tst_check(zox_getv(player, PlayerState) == zox_player_state_playing, "the player isn't playing again");
    zox_tst_check(zox_valid(character), "the player has no character");
    if (!zox_valid(character)) {
        return;
    }
    zox_tst_check(!zox_has(character, Dead), "the character is still Dead");
    const entity health = zox_get_child_by_id(world, character, zox_id(StatHealth));
    const float value = zox_valid(health) ? zox_getv(health, StatValue) : -1;
    const float max = zox_valid(health) ? zox_getv(health, StatValueMax) : -1;
    zox_log("[tst] respawned after [%.1fs], character [%s] was [%s], health [%.1f] of [%.1f]",
        zox_current_time - zox_tst_respawn_time, zox_get_name(character),
        zox_get_name(zox_tst_respawn_old_character), value, max);
    zox_tst_check(value > 0 && value >= max, "health [%.1f] of [%.1f] after respawning", value, max);
}

// tst: far_respawn, the same with its bed (HomePosition) where it stood and its body placed 640 blocks off: killed once
//  its bed's chunk streamed away, it waits for that land again, then spawns at its bed (not on the ground it died by)
#define zox_tst_far_respawn_blocks 640
byte zox_tst_far_respawn_stage = 0;     // 0 playing, 1 placed far off, 2 its bed's chunk gone
float zox_tst_far_respawn_off = -1;     // the new character from its bed

static inline byte zox_tst_far_respawn_home_in(ecs* world, entity player) {
    const entity terrain = local_terrain;
    return terrain_voxel_at(world, terrain, real_position_to_block_position(zox_getv(player, HomePosition),
        zox_getv(terrain, BlockScale))) >= 0;
}

byte zox_tst_far_respawn_ready(ecs* world) {
    const entity player = zox_players[0];
    if (zox_tst_far_respawn_stage == 0) {
        zox_tst_waiting = "playing";
        if (!zox_tst_player_spawn_ready(world) || zox_getv(player, PlayerState) != zox_player_state_playing) {
            return 0;
        }
        const entity character = zox_get_link(world, player, CharacterLink);
        float3 at = zox_getv(character, Position3D);
        zox_setv(player, HomePosition, at);
        at.x += zox_tst_far_respawn_blocks * zox_getv(local_terrain, BlockScale);
        place_character(world, character, at);
        zox_tst_far_respawn_stage = 1;
        return 0;
    }
    if (zox_tst_far_respawn_stage == 1) {
        zox_tst_waiting = "its bed's chunk to stream away";
        if (zox_tst_far_respawn_home_in(world, player)) {
            return 0;
        }
        zox_tst_far_respawn_stage = 2;
    }
    if (!zox_tst_player_respawn_ready(world)) {
        return 0;
    }
    zox_tst_far_respawn_off = float3_distance(zox_getv(zox_get_link(world, player, CharacterLink), Position3D),
        zox_getv(player, HomePosition));
    return 1;
}

void zox_tst_far_respawn_check(ecs* world) {
    zox_tst_player_respawn_check(world);
    zox_tst_check(zox_tst_far_respawn_stage == 2, "its bed's land never streamed away");
    zox_tst_check(!zox_has(zox_players[0], Respawning), "the player is still Respawning");
    zox_tst_check(zox_tst_far_respawn_off >= 0 && zox_tst_far_respawn_off < 1, "it respawned [%.2f] from its bed",
        zox_tst_far_respawn_off);
}

// tst: xr_respawn, the same in XR (the simulator), and placing its body: playing, the character placed 4 units off
//  (place_character, as a teleport does): 120 frames on it's still there, the view went with it (it didn't walk
//  back to the view, xr/fun/body.c xr_body_placed_event); then killed, 60 frames after respawning the view is the new
//  body's: no lead on it (xr_stick_lead), the eyes over it
int zox_tst_xr_respawn_frames = 0;
float3 zox_tst_xr_respawn_placed;
float zox_tst_xr_respawn_walked = -1;  // the placed body from its place, flat, 120 frames on
float zox_tst_xr_respawn_apart = -1;   // the eyes from the new body, flat

static inline float zox_tst_xr_respawn_flat(float3 a, float3 b) {
    return sqrtf((a.x - b.x) * (a.x - b.x) + (a.z - b.z) * (a.z - b.z));
}

byte zox_tst_xr_respawn_ready(ecs* world) {
    const entity character = zox_get_link(world, zox_players[0], CharacterLink);
    if (zox_tst_xr_respawn_walked < 0) {
        zox_tst_waiting = "the placed body to stay";
        if (!zox_tst_player_spawn_ready(world) || !zox_valid(character) ||
            zox_getv(zox_players[0], PlayerState) != zox_player_state_playing) {
            return 0;
        }
        const int f = ++zox_tst_xr_respawn_frames;
        if (f == 30) {
            const float3 at = zox_getv(character, Position3D);
            zox_tst_xr_respawn_placed = (float3) { at.x + 4, at.y, at.z };
            place_character(world, character, zox_tst_xr_respawn_placed);
        } else if (f == 150) {
            zox_tst_xr_respawn_walked = zox_tst_xr_respawn_flat(zox_getv(character, Position3D), zox_tst_xr_respawn_placed);
            zox_tst_xr_respawn_frames = 0;
        }
        return 0;
    }
    if (!zox_tst_player_respawn_ready(world)) {
        return 0;
    }
    zox_tst_waiting = "the respawned view to settle";
    if (++zox_tst_xr_respawn_frames < 60) {
        return 0;
    }
    zox_tst_xr_respawn_apart = zox_tst_xr_respawn_flat(zox_getv(xr_camera, Position3D), zox_getv(character, Position3D));
    return 1;
}

void zox_tst_xr_respawn_check(ecs* world) {
    zox_tst_player_respawn_check(world);
    zox_log("[tst] [metric] xr_respawn placed, the body [%.2f] from its place after; respawned, the eyes [%.2f] from it, its lead [%.2f]",
        zox_tst_xr_respawn_walked, zox_tst_xr_respawn_apart, float3_length(xr_stick_lead));
    zox_tst_check(zox_tst_xr_respawn_walked >= 0 && zox_tst_xr_respawn_walked < 0.3f,
        "the placed body walked [%.2f] from its place (back to the view)", zox_tst_xr_respawn_walked);
    zox_tst_check(zox_tst_xr_respawn_apart >= 0 && zox_tst_xr_respawn_apart < 0.5f, "the view is [%.2f] from the respawned body",
        zox_tst_xr_respawn_apart);
    zox_tst_check(float3_length(xr_stick_lead) < 0.05f, "the view leads the respawned body by [%.2f]", float3_length(xr_stick_lead));
}
