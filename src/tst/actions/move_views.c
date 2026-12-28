// tool: move_views, a strip of frames across each of the body's moves, to look at (bash bsh/tools/move_views.sh)
//  - the player's body in the void (zox_tst_void_setup), seen from its right side (the draw and put back from behind
//    too), as others see it: the camera off its head (no first person look, the head's)
//  - given a sword (on the back, slash on the bar), a cookie and a block; then each move in turn, shot a few frames
//    across it into tst/actions/move_views/<move>_<frame>.bmp: idle, walk, run, crouch (walking), jump (its takeoff,
//    air and landing: up and down by its velocity under gravity, on the ground before and after: Grounded), fall (a
//    long drop off a ledge, then landing); punch; the draw, a cut and a stab, the put back (picked, their swings
//    timed by their skills); a cookie and a block held, walking
//  - zox_tst_moves=walk,run,jump bash bsh/tools/move_views.sh: only those moves
//  - no swim or climb: the body has no pose of its own for them
// the held slot with the sword
static entity zox_tst_sword_slot(ecs* world, entity character) {
    entity found = 0;
    entity_array_d* slots = held_slots(world, character);
    for (size_t k = 0; k < slots->size && !found; k++) {
        const entity item = zox_get_link(world, slots->data[k], DataLink);
        found = zox_valid(item) && zox_has(item, Sword) ? slots->data[k] : 0;
    }
    dispose_entity_array_d(slots);
    return found;
}

typedef struct {
    const char* name;
    float settle;       // seconds in it before its first frame
    float seconds;      // across its frames
    byte behind;        // seen from behind, else its right side
} zox_tst_move;

enum { zox_tst_move_idle, zox_tst_move_walk, zox_tst_move_run, zox_tst_move_crouch, zox_tst_move_jump, zox_tst_move_fall,
    zox_tst_move_punch, zox_tst_move_draw, zox_tst_move_cut, zox_tst_move_stab, zox_tst_move_put_back,
    zox_tst_move_draw_behind, zox_tst_move_put_back_behind, zox_tst_move_item, zox_tst_move_block, zox_tst_moves };
const zox_tst_move zox_tst_move_list[zox_tst_moves] = {
    { "idle", 0.5f, 2.0f, 0 },
    { "walk", 1.0f, 0.8f, 0 },
    { "run", 1.0f, 0.6f, 0 },
    { "crouch", 1.0f, 1.0f, 0 },
    { "jump", 0.4f, 1.9f, 0 },     // crouched, its takeoff at 0.7 (zox_tst_move_lift), in the air 1.2s, landed
    { "fall", 0.2f, 1.9f, 0 },     // dropping 1.6s, landed
    { "punch", 0, 0, 0 },           // a swing's: across its own time
    { "draw", 0, 0, 0 },
    { "cut", 0, 0, 0 },
    { "stab", 0, 0, 0 },
    { "put_back", 0, 0, 0 },
    { "draw_behind", 0, 0, 1 },
    { "put_back_behind", 0, 0, 1 },
    { "item", 1.0f, 0.8f, 0 },
    { "block", 1.0f, 0.8f, 0 },
};
#define zox_tst_move_frames 8
#define zox_tst_move_gravity 10.0f
#define zox_tst_move_lift 0.7       // seconds in, the jump's takeoff
#define zox_tst_move_jump_crouch 0.3    // seconds crouched before it
#define zox_tst_move_jump_speed 6.0f
#define zox_tst_move_drop 1.6       // seconds the fall drops
byte zox_tst_move_stage = 0;
byte zox_tst_move_at = 0;
byte zox_tst_move_frame = 0;
double zox_tst_move_time = 0;
double zox_tst_move_swing = 0;      // its swing's start, 0 till it starts
byte zox_tst_move_calm = 0;         // frames the camera's been off the head, the body built

// the action bar's slot holding data of a kind (its index), 255 none; kind 0 an empty one
static byte zox_tst_move_slot(ecs* world, entity actionbar, entity kind) {
    entity slots[zox_children_capacity];
    const uint count = zox_get_children_by_id(world, actionbar, slots, zox_children_capacity, zox_id(Slot));
    for (uint i = 0; i < count; i++) {
        const entity data = zox_get_link(world, slots[i], DataLink);
        if (kind ? zox_valid(data) && (zox_getp(world, data) == kind || data == kind) : !zox_valid(data)) {
            return zox_getv(slots[i], ChildIndex);
        }
    }
    return 255;
}

// the slot's data (a skill's or item's)
static entity zox_tst_move_data(ecs* world, entity actionbar, byte index) {
    entity slots[zox_children_capacity];
    const uint count = zox_get_children_by_id(world, actionbar, slots, zox_children_capacity, zox_id(Slot));
    for (uint i = 0; i < count; i++) {
        if (zox_getv(slots[i], ChildIndex) == index) {
            return zox_get_link(world, slots[i], DataLink);
        }
    }
    return 0;
}

static entity zox_tst_move_give(ecs* world, entity realm, byte sword, byte block) {
    zox_tst_held_sword = sword;
    zox_tst_held_block = block;
    zox_tst_held_cube = block;
    const entity found = zox_tst_held_cookie(world, realm);
    zox_tst_held_sword = zox_tst_held_block = zox_tst_held_cube = 0;
    return found;
}

// held in place (up by its height), moving by its velocity (its pose's), on the ground or not, the camera beside or
//  behind it, level; 0 if the camera was put back on its head (a body rebuilt moves what rides its bones), off it again
static byte zox_tst_move_place(ecs* world, entity character, float3 velocity, float height, byte behind) {
    zox_setv(character, Position3D, float3_add(zox_tst_void_spot, (float3) { 0, height, 0 }));
    zox_setv(character, Rotation3D, quaternion_identity);
    zox_setv(character, Velocity3D, velocity);
    zox_setv(character, Grounded, height > 0 || velocity.y ? ground_state_air : ground_state_grounded);
    const entity camera = zox_get_link(world, dbg_player, CameraLink);
    const byte off = !zox_get_parent(world, camera);
    if (!off) {
        zox_set_parent(world, camera, 0);
    }
    // where physics moves it this frame, before it's drawn
    const float3 target = float3_add(float3_add(zox_tst_void_spot, (float3) { 0, height - 0.05f, 0 }),
        float3_scale(velocity, (float) zox_delta_time));
    const float distance = float3_length(zox_getv(character, Bounds3D)) / sinf(25 * degreesToRadians) * 0.6f;
    const float3 from = behind ? (float3) { 0, 0.25f, -1 } : (float3) { -1, 0, 0 };
    const float3 eye = float3_add(target, float3_scale(float3_normalize(from), distance));
    zox_setv(camera, Position3D, eye);
    zox_setv(camera, Rotation3D, camera_look_at(eye, target));
    return off;
}

// the move's velocity at t (seconds in it), and its height off the ground: walking ahead, a jump's rise and fall
//  (on the ground before and after), a long drop
static float3 zox_tst_move_velocity(byte move, double t, float* height) {
    const float walk = max_velocity3D.y;
    *height = 0;
    switch (move) {
        case zox_tst_move_walk: case zox_tst_move_item: case zox_tst_move_block:
            return (float3) { 0, 0, walk };
        case zox_tst_move_run:
            return (float3) { 0, 0, walk * (float) run_speed };
        case zox_tst_move_crouch:
            return (float3) { 0, 0, walk * 0.45f };
        case zox_tst_move_fall: {
            const float drop = (float) fmin(t, zox_tst_move_drop);
            const float fallen = zox_tst_move_gravity * zox_tst_move_drop * zox_tst_move_drop / 2;
            *height = t < zox_tst_move_drop ? fallen - zox_tst_move_gravity * drop * drop / 2 : 0;
            return (float3) { 0, t < zox_tst_move_drop ? -zox_tst_move_gravity * drop : 0, 0 };
        }
        case zox_tst_move_jump: {
            const float air = (float) (t - zox_tst_move_lift);
            const float flight = 2 * zox_tst_move_jump_speed / zox_tst_move_gravity;
            if (air <= 0 || air >= flight) {
                return float3_zero;
            }
            *height = zox_tst_move_jump_speed * air - zox_tst_move_gravity * air * air / 2;
            return (float3) { 0, zox_tst_move_jump_speed - zox_tst_move_gravity * air, 0 };
        }
    }
    return float3_zero;
}

// the slot a move picks (its skill or item), 255 none; moving about, an empty one (both arms swing, none raised)
static byte zox_tst_move_pick(ecs* world, entity character, entity actionbar, byte move) {
    const entity realm = zox_get_link(world, character, RealmLink);
    switch (move) {
        case zox_tst_move_idle: case zox_tst_move_walk: case zox_tst_move_run: case zox_tst_move_crouch:
        case zox_tst_move_jump: case zox_tst_move_fall:
            return zox_tst_move_slot(world, actionbar, 0);
        case zox_tst_move_punch: case zox_tst_move_put_back: case zox_tst_move_put_back_behind:
            return zox_tst_move_slot(world, actionbar, zox_get_link(world, realm, StartingSkillLink));
        case zox_tst_move_draw: case zox_tst_move_draw_behind: case zox_tst_move_cut: case zox_tst_move_stab: {
            const entity slot = zox_tst_sword_slot(world, character);
            return slot ? zox_tst_move_slot(world, actionbar, wield_skill_of(world, zox_get_link(world, slot, DataLink))) : 255;
        }
        case zox_tst_move_item:
            return zox_tst_move_slot(world, actionbar, zox_tst_move_give(world, realm, 0, 0));
        case zox_tst_move_block:
            return zox_tst_move_slot(world, actionbar, zox_tst_move_give(world, realm, 0, 1));
    }
    return 255;
}

// a swing move's swing: begun by its skill (a punch, a cut or a stab), or picking it (a draw, a put back); 1 once
//  it runs
static byte zox_tst_move_swing_start(ecs* world, entity character, entity actionbar, entity skeleton, byte move) {
    const byte kinds[zox_tst_moves] = { [zox_tst_move_punch] = zox_swing_punch, [zox_tst_move_draw] = zox_swing_draw,
        [zox_tst_move_cut] = zox_swing_cut, [zox_tst_move_stab] = zox_swing_stab, [zox_tst_move_put_back] = zox_swing_draw,
        [zox_tst_move_draw_behind] = zox_swing_draw, [zox_tst_move_put_back_behind] = zox_swing_draw };
    const byte kind = kinds[move];
    if (zox_getv(skeleton, SwingStart) >= zox_tst_move_time && zox_getv(skeleton, SwingKind) == kind) {
        return 1;
    }
    if (kind == zox_swing_draw) {
        return 0;   // picked: it reaches for it (or puts it back) itself
    }
    // the last swing done, then its skill's
    if (zox_current_time - zox_getv(skeleton, SwingStart) < zox_getv(skeleton, SwingSpeed) + 0.2) {
        return 0;
    }
    const entity skill = zox_tst_move_data(world, actionbar, zox_getv(character, ActionIndex));
    if (zox_valid(skill) && zox_has(skill, SwingTime)) {
        skeleton_swing_begin(world, character, skill, zox_current_time, zox_getv(skill, SwingTime), kind, float3_zero);
    }
    return 0;
}

byte zox_tst_move_views_ready(ecs* world) {
    if (!zox_tst_move_stage) {
        if (!zox_tst_player_spawn_ready(world)) {
            return 0;
        }
        zox_tst_move_stage = 1;
    }
    zox_tst_progress(zox_tst_move_stage * 1000 + zox_tst_move_at * 10 + zox_tst_move_frame);
    const entity character = zox_tst_player_character(world);
    const entity actionbar = zox_get_child_by_id(world, character, zox_id(Actionbar));
    const entity skeleton = get_skeleton(world, character);
    const entity realm = zox_get_link(world, character, RealmLink);
    if (!zox_valid(skeleton)) {
        return 0;
    }
    if (zox_tst_move_stage == 1) {
        zox_tst_waiting = "a sword, a cookie and a block given";
        for (byte i = 0; i < 3; i++) {
            const entity item = zox_tst_move_give(world, realm, i == 0, i == 2);
            if (!zox_valid(item) || !add_item_to_slot_manager(world, actionbar, character, item, 1)) {
                zox_tst_check(0, "no item [%i] to give, or the action bar is full", i);
                return 1;
            }
        }
        zox_add(character, RaycastVoxelData);   // a melee's ray (the void has no terrain)
        zox_tst_move_stage = 2;
        return 0;
    }
    if (zox_tst_move_stage == 2) {
        zox_tst_waiting = "the sword on the back, slash on the bar";
        if (zox_tst_move_pick(world, character, actionbar, zox_tst_move_draw) == 255) {
            return 0;
        }
        zox_setv(character, ActionIndex, zox_tst_move_slot(world, actionbar, zox_get_link(world, realm, StartingSkillLink)));
        zox_tst_move_stage = 3;
        zox_tst_move_time = zox_current_time;
        return 0;
    }
    if (zox_tst_move_at >= zox_tst_moves) {
        return !zox_screenshot_request[0];
    }
    const byte move = zox_tst_move_at;
    const zox_tst_move* m = &zox_tst_move_list[move];
    const double t = zox_current_time - zox_tst_move_time;
    zox_tst_waiting = m->name;
    // only the moves asked for (zox_tst_moves=walk,run)
    const char* only = getenv("zox_tst_moves");
    if (only && only[0]) {
        char wanted[64];
        snprintf(wanted, sizeof(wanted), ",%s,", m->name);
        char list[256];
        snprintf(list, sizeof(list), ",%s,", only);
        if (!strstr(list, wanted)) {
            zox_tst_move_at++;
            zox_tst_move_time = zox_current_time;
            return 0;
        }
    }
    // the jump's crouch before it leaves the ground (characters/jump), held deep a while for the strip to see it (a
    //  jump's is zox_jump_crouch_time, shorter than a frame or two here)
    if (move == zox_tst_move_jump && t >= zox_tst_move_lift - zox_tst_move_jump_crouch && t < zox_tst_move_lift) {
        zox_setv(skeleton, JumpCrouch, (float) fmin(zox_tst_move_lift - t, 0.01));
    }
    float height;
    const float3 velocity = zox_tst_move_velocity(move, t, &height);
    const byte placed = zox_tst_move_place(world, character, velocity, height, m->behind);
    if (move == zox_tst_move_run || move == zox_tst_move_walk || move == zox_tst_move_jump || move == zox_tst_move_fall) {
        zox_log("[tst] move_views [%s] t [%.2f] run [%.2f] air [%.2f] dip [%.2f]", m->name, t, zox_getv(skeleton, RunBlend),
            zox_getv(skeleton, AirBlend), zox_getv(skeleton, LandDip));
    }
    zox_setv(skeleton, CrouchState, move == zox_tst_move_crouch ? 2 : 0);
    const byte pick = zox_tst_move_pick(world, character, actionbar, move);
    if (pick != 255 && zox_getv(character, ActionIndex) != pick) {
        zox_setv(character, ActionIndex, pick);
    }
    zox_tst_move_calm = placed && zox_getv(character, BodyDirty) == zox_generate_body_end ? zox_tst_move_calm + 1 : 0;
    if (zox_screenshot_request[0] || zox_tst_move_calm < 3) {
        return 0;
    }
    // its frames across it: a swing's across its time, from its start
    double first = zox_tst_move_time + m->settle, across = m->seconds;
    if (!m->seconds) {
        if (!zox_tst_move_swing && zox_tst_move_swing_start(world, character, actionbar, skeleton, move)) {
            zox_tst_move_swing = zox_getv(skeleton, SwingStart);
        }
        if (!zox_tst_move_swing) {
            if (t > 6) {
                zox_log("[tst] move_views [%s] never started", m->name);
                zox_tst_move_at++;
                zox_tst_move_time = zox_current_time;
            }
            return 0;
        }
        first = zox_tst_move_swing;
        across = zox_getv(skeleton, SwingSpeed);
    }
    if (zox_current_time < first + across * zox_tst_move_frame / (zox_tst_move_frames - 1)) {
        return 0;
    }
    char name[96];
    snprintf(name, sizeof(name), "%s_%i.bmp", m->name, zox_tst_move_frame);
    snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path(name));
    zox_tst_move_frame++;
    if (zox_tst_move_frame >= zox_tst_move_frames) {
        zox_tst_move_frame = 0;
        zox_tst_move_swing = 0;
        zox_tst_move_at++;
        zox_tst_move_time = zox_current_time;
    }
    return 0;
}

void zox_tst_move_views_check(ecs* world) {
    (void) world;
    zox_tst_check(zox_tst_move_at >= zox_tst_moves, "the moves stopped at [%i]", zox_tst_move_at);
}

void zox_tsts_move_views(ecs* world) {
    zox_tst_add("move_views", zox_tst_move_views_ready, zox_tst_move_views_check, 120);
    zox_tst_set_setup("move_views", zox_tst_void_setup, 1);
    zox_tst_set_app("move_views");
    zox_tst_set_tool("move_views");
}
