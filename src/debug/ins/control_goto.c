// the control pipe's goto <word> [radius] (control.c): the player's character walks itself to the nearest match (near's,
//  control_rays.c), by a scripted stick and turn (player_script_stick, player_script_turn: as a player would, the
//  body in a headset, the view following by the room); a moving character followed; a step ahead hopped (npc_step_ahead)
//  - reached: within control_goto_reach blocks, facing it; stuck: under half a block in control_goto_stuck seconds;
//    given up after control_goto_limit seconds; goto off stops it. Each replies once
#define control_goto_reach 1.5f
#define control_goto_stuck 4.0
#define control_goto_limit 40.0
#define control_goto_turn_max 0.08f     // radians a frame

static struct {
    byte on;
    entity target;          // a character followed, else at
    float3 at;
    char label[80];
    double start;
    double moved_time;      // last half a block on
    float3 moved_from;
    char said[200];         // its end: reached, stuck
} control_go;

static void control_goto_stop() {
    control_go.on = 0;
    player_script_stick = float2_zero;
    player_script_turn = 0;
}

// goto <word> [radius] | goto off: its start's reply into out
static void control_goto(ecs* world, entity player, const char* rest, char* out, size_t size) {
    char word[32];
    int radius;
    float3 eyes;
    control_found found[control_near_max];
    control_goto_stop();
    if (!strcmp(rest, "off")) {
        snprintf(out, size, "goto: off");
        return;
    }
    const entity character = zox_get_link(world, player, CharacterLink);
    const int count = zox_valid(character) ? control_find(world, player, rest, found, &eyes, word, &radius) : -1;
    if (count <= 0) {
        snprintf(out, size, "goto: no %s within reach", rest);
        return;
    }
    control_go.on = 1;
    control_go.target = found[0].e;
    control_go.at = found[0].at;
    snprintf(control_go.label, sizeof(control_go.label), "%s", found[0].label);
    control_go.start = control_go.moved_time = zox_current_time;
    control_go.moved_from = zox_getv(character, Position3D);
    control_go.said[0] = 0;
    snprintf(out, size, "goto: walking to %s, %.2f away", found[0].label, found[0].distance);
}

// a frame of it: turned to the target, walked on while facing it near enough; its end's reply when done, else NULL
static const char* control_goto_step(ecs* world, entity player) {
    if (!control_go.on) {
        return NULL;
    }
    char* text = control_go.said;
    const size_t size = sizeof(control_go.said);
    const entity character = zox_get_link(world, player, CharacterLink);
    if (!zox_valid(character) || !zox_valid(local_terrain)) {
        control_goto_stop();
        snprintf(text, size, "goto: no character");
        return text;
    }
    if (control_go.target && zox_valid(control_go.target)) {
        control_go.at = zox_getv(control_go.target, Position3D);
    }
    const float scale = zox_getv(local_terrain, BlockScale);
    const float3 position = zox_getv(character, Position3D);
    const float3 way = { control_go.at.x - position.x, 0, control_go.at.z - position.z };
    const float distance = float3_length(way);
    const float4 rotation = zox_getv(character, Rotation3D);
    const float3 forward = float4_rotate_float3(rotation, (float3) { 0, 0, is_camera_positive_z ? 1 : -1 });
    const float error = atan2f(forward.z * way.x - forward.x * way.z, forward.x * way.x + forward.z * way.z);
    const byte there = distance <= control_goto_reach * scale;
    // turned by physics (first person's default) it wants to face the way, else it's turned a step a frame
    const byte physics_turn = player_physics_turn && !zox_xr_active;
    if (physics_turn && distance > 0.001f) {
        zox_setv(character, FaceDirection, float3_normalize(way));
    }
    player_script_turn = physics_turn ? 0 : clampf(error, -control_goto_turn_max, control_goto_turn_max);
    player_script_stick = (float2) { 0, !there && fabsf(error) < 0.6f };
    const float3 flat = { forward.x, 0, forward.z };
    if (player_script_stick.y && zox_getv(character, CanJump) && !zox_getv(character, JumpState) &&
        npc_step_ahead(world, character, position, float3_normalize(flat), zox_getv(character, Bounds3D))) {
        zox_setv(character, JumpState, zox_dirty_trigger);
    }
    if (float3_distance(position, control_go.moved_from) > scale * 0.5f) {
        control_go.moved_from = position;
        control_go.moved_time = zox_current_time;
    }
    if (there && fabsf(error) < 0.15f) {
        snprintf(text, size, "goto: reached %s at %.2f", control_go.label, distance);
    } else if (zox_current_time - control_go.moved_time > control_goto_stuck || zox_current_time - control_go.start > control_goto_limit) {
        snprintf(text, size, "goto: stuck at [%.1f %.1f %.1f], %s %.2f away", position.x, position.y, position.z,
            control_go.label, distance);
    } else {
        return NULL;
    }
    control_goto_stop();
    return text;
}
