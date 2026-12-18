// tool: move_views, a strip of frames across each of the body's moves, to look at (bash bsh/tools/move_views.sh)
//  - the player's body in the void (zox_tst_void_setup), seen from its right side (the draw and put back from behind
//    too), as others see it: the camera off its head (no first person look, the head's)
//  - given a sword (on the back, slash on the bar), a cookie and a block; then each move in turn, shot a few frames
//    across it into tst/actions/move_views/<move>_<frame>.bmp: idle, walk, run, crouch (walking), jump (its takeoff,
//    air and landing: its rise and fall by its velocity, held in place), fall; punch; the draw, a cut and a stab,
//    the put back (picked, their swings timed by their skills); a cookie and a block held, walking
//  - no swim or climb: the body has no pose of its own for them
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
    { "jump", 0.5f, 1.2f, 0 },
    { "fall", 0.6f, 0.8f, 0 },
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
#define zox_tst_move_frames 6
byte zox_tst_move_stage = 0;
byte zox_tst_move_at = 0;
byte zox_tst_move_frame = 0;
double zox_tst_move_time = 0;
double zox_tst_move_swing = 0;      // its swing's start, 0 till it starts
byte zox_tst_move_calm = 0;         // frames the camera's been off the head, the body built

// the action bar's slot holding data of a kind (its index), 255 none
static byte zox_tst_move_slot(ecs* world, entity actionbar, entity kind) {
    entity slots[zox_children_capacity];
    const uint count = zox_get_children_by_id(world, actionbar, slots, zox_children_capacity, zox_id(Slot));
    for (uint i = 0; i < count; i++) {
        const entity data = zox_get_link(world, slots[i], DataLink);
        if (zox_valid(data) && (zox_getp(world, data) == kind || data == kind)) {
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

// held in place, moving by its velocity (its pose's), the camera beside or behind it; 0 if the camera was put back
//  on its head (a body rebuilt moves what rides its bones), off it again
static byte zox_tst_move_place(ecs* world, entity character, float3 velocity, byte behind) {
    zox_setv(character, Position3D, zox_tst_void_spot);
    zox_setv(character, Rotation3D, quaternion_identity);
    zox_setv(character, Velocity3D, velocity);
    const entity camera = zox_get_link(world, dbg_player, CameraLink);
    const byte off = !zox_get_parent(world, camera);
    if (!off) {
        zox_set_parent(world, camera, 0);
    }
    const float3 target = float3_add(zox_tst_void_spot, (float3) { 0, -0.05f, 0 });
    const float distance = float3_length(zox_getv(character, Bounds3D)) / sinf(25 * degreesToRadians) * 0.6f;
    const float3 from = behind ? (float3) { 0, 0.25f, -1 } : (float3) { -1, 0.1f, 0 };
    const float3 eye = float3_add(target, float3_scale(float3_normalize(from), distance));
    zox_setv(camera, Position3D, eye);
    zox_setv(camera, Rotation3D, camera_look_at(eye, target));
    return off;
}

// the move's velocity at t (seconds in it): walking ahead, a jump's rise and fall (its takeoff and landing on the
//  ground, still)
static float3 zox_tst_move_velocity(byte move, double t) {
    const float walk = max_velocity3D.y;
    const zox_tst_move* m = &zox_tst_move_list[move];
    switch (move) {
        case zox_tst_move_walk: case zox_tst_move_item: case zox_tst_move_block:
            return (float3) { 0, 0, walk };
        case zox_tst_move_run:
            return (float3) { 0, 0, walk * (float) run_speed };
        case zox_tst_move_crouch:
            return (float3) { 0, 0, walk * 0.45f };
        case zox_tst_move_fall:
            return (float3) { 0, -6, 0 };
        case zox_tst_move_jump: {
            const double air = t - m->settle - 0.1;
            return (float3) { 0, air > 0 && air < 0.8 ? 4 - 10 * (float) air : 0, 0 };
        }
    }
    return float3_zero;
}

// the slot a move picks (its skill or item), 255 none
static byte zox_tst_move_pick(ecs* world, entity character, entity actionbar, byte move) {
    const entity realm = zox_get_link(world, character, RealmLink);
    switch (move) {
        case zox_tst_move_punch: case zox_tst_move_put_back: case zox_tst_move_put_back_behind:
            return zox_tst_move_slot(world, actionbar, meta_skill_punch);
        case zox_tst_move_draw: case zox_tst_move_draw_behind: case zox_tst_move_cut: case zox_tst_move_stab: {
            entity back = 0;
            const entity weapon = wield_weapon(world, character, &back);
            return zox_valid(weapon) ? zox_tst_move_slot(world, actionbar, wield_skill_of(world, weapon)) : 255;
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
        zox_setv(character, ActionIndex, zox_tst_move_slot(world, actionbar, meta_skill_punch));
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
    const byte placed = zox_tst_move_place(world, character, zox_tst_move_velocity(move, t), m->behind);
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
