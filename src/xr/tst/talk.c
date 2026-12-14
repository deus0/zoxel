// tst: xr_talk, an XR player talks to a quest giver as on the headset, on the simulator (the test level)
//  - a quest giver (npcs tst quest_dialogue's) stood where the left hand's ray meets the ground, LT on it opens its
//    dialogue (dialogue_begin_system, the controller talking for its character)
//  - each line's button (Next, then Accept, the first choice) pointed at by the right hand's ray and clicked by RT
//    (in 3D its text never typed out, its Next never showed; its choices sat on each other, the ray flickered)
//  - the dialogue closes and the quest is taken, nothing crashed (the camera's missing blur once did)
//  - the player's head is the headset's: never turned to the npc (look_at), the npc's turns to the player
//  - the rays stay the input: no navigator on through it (play test: it seemed to turn on as they talked); the right
//    ray crosses the npc's name label and marker first, then lands on the buttons (it stayed on the label: a link of
//    many, the first kept)
//  - the dialogue sits over the npc's head, fixed as the head turns (it orbited ahead of the view), the name label over
//    it while it's open, back down once it's gone
//  - run: bash bsh/tst.sh xr_talk
int zox_tst_xr_qt_stage = 0;
int zox_tst_xr_qt_frames = 0;
int zox_tst_xr_qt_click = 0;      // frames the right ray has been on a button
entity zox_tst_xr_qt_npc = 0;
byte zox_tst_xr_qt_opened = 0;
byte zox_tst_xr_qt_closed = 0;
int zox_tst_xr_qt_clicks = 0;
int zox_tst_xr_qt_turned = 0;     // frames the player's head had a look target
byte zox_tst_xr_qt_npc_looked = 0;
int zox_tst_xr_qt_navigating = 0;   // frames of the dialogue a navigator was on (xr_navigating, a device's Navigator)
entity zox_tst_xr_qt_window = 0;
float3 zox_tst_xr_qt_over;          // the dialogue's offset from the npc's head, as the head began turning
float zox_tst_xr_qt_drift = -1;     // its most change after, as the head turned
int zox_tst_xr_qt_label_over = 0;   // frames the name label was over the dialogue's top, of
int zox_tst_xr_qt_label_frames = 0;
float zox_tst_xr_qt_label_after = -1;   // the name label's height over the head once the dialogue's gone

static inline void zox_tst_xr_qt_next() {
    zox_tst_xr_qt_stage++;
    zox_tst_xr_qt_frames = 0;
}

// the npc stood on the block the left ray hits
static inline byte zox_tst_xr_qt_place(ecs* world, entity left) {
    const RaycastVoxelData* ray = zox_get(left, RaycastVoxelData);
    if (ray->result == rayhit_character) {
        return ray->chunk == zox_tst_xr_qt_npc;
    }
    if (ray->result == rayhit_terrain) {
        const float3 at = float3_add(ray->hit, (float3) { 0, zox_getv(zox_tst_xr_qt_npc, Bounds3D).y + 0.01f, 0 });
        zox_setv(zox_tst_xr_qt_npc, Position3D, at);
        zox_setv(zox_tst_xr_qt_npc, Velocity3D, float3_zero);
    }
    return 0;
}

// a hand, held below the head, aimed at a point (in the head's frame: in play the room moves with the body)
static inline void zox_tst_xr_hand_aim_point(ecs* world, byte hand, float3 point) {
    const float3 from = zox_getv(xr_controllers[hand], Position3D);
    const float3 along = float4_rotate_float3(quaternion_inverse(zox_getv(xr_camera, Rotation3D)),
        float3_normalize(float3_sub(point, from)));
    xr_script_point_place[hand] = (float3) { hand == xr_hand_right ? 0.18f : -0.18f, -0.25f, -0.25f };
    xr_script_point_euler[hand] = (float3) { asinf(along.y), atan2f(-along.x, -along.z), 0 };
    xr_script_point_on[hand] = 1;
}

// and at an element's middle on its canvas3
static inline void zox_tst_xr_hand_aim(ecs* world, byte hand, entity element) {
    const entity canvas = zox_get_parent_by_id(world, element, zox_id(Canvas3));
    const int2 size = zox_getv(canvas, LayoutSize);
    const CanvasViewport viewport = { .position = int2_zero, .size = size, .aspect_ratio = 1 };
    const int4 b = get_element_pointer_bounds(world, &viewport, element, zox_getv(element, Position2), zox_getv(element, LayoutSize));
    // its quad's aspect wide (ui3_ray_hit)
    const float3 local = { ((b.x + b.y) * 0.5f / size.x - 0.5f) * size.x / size.y, (b.z + b.w) * 0.5f / size.y - 0.5f, 0 };
    zox_tst_xr_hand_aim_point(world, hand, float4x4_multiply_float3(zox_getv(canvas, TransformMatrix), local));
}

// a navigator on: XR's (the right hand's stick selection) or any of the player's devices selecting by one
static inline byte zox_tst_xr_qt_navigator(ecs* world) {
    byte on = xr_navigating;
    iter it = zox_children(world, zox_players[0]);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            on |= zox_has(it.entities[i], Navigator) && !zox_has(it.entities[i], Disabled);
        }
    }
    return on;
}

// the npc's head: the top of its bounds (its labels' UITrail is from there)
static inline float3 zox_tst_xr_qt_head(ecs* world) {
    return float3_add(zox_getv(zox_tst_xr_qt_npc, Position3D), (float3) { 0, zox_getv(zox_tst_xr_qt_npc, Bounds3D).y, 0 });
}

// the head turned, the right ray swept over the npc's name label and marker: the dialogue's offset from its head kept,
//  the label over the dialogue
static inline void zox_tst_xr_qt_turn(ecs* world, int f) {
    xr_script_head_euler = (float3) { 0, 0.5f * sinf(f * 0.07f), 0 };
    const entity label = zox_get_link(world, zox_tst_xr_qt_npc, NameLabelLink);
    const entity marker = zox_get_link(world, zox_tst_xr_qt_npc, MarkerLink);
    const entity over = (f / 20) % 2 && zox_valid(marker) ? marker : label;
    if (zox_valid(over)) {
        zox_tst_xr_hand_aim_point(world, xr_hand_right, zox_getv(over, Position3D));
    }
    const entity window = zox_tst_xr_qt_window;
    if (f < 20 || !zox_valid(window)) {
        return;
    }
    const float3 offset = float3_sub(zox_getv(window, Position3D), zox_tst_xr_qt_head(world));
    if (f == 20) {
        zox_tst_xr_qt_over = offset;
        zox_tst_xr_qt_drift = 0;
    }
    zox_tst_xr_qt_drift = float_max(zox_tst_xr_qt_drift, float3_distance(offset, zox_tst_xr_qt_over));
    zox_tst_xr_qt_label_frames++;
    zox_tst_xr_qt_label_over += zox_valid(label) &&
        zox_getv(label, Position3D).y > zox_getv(window, Position3D).y + zox_getv(window, Scale1) / 2;
}

static inline void zox_tst_xr_qt_aim(ecs* world, entity element) {
    zox_tst_xr_hand_aim(world, xr_hand_right, element);
}

// the dialogue's first shown button (Next, or the first choice: Accept)
static inline entity zox_tst_xr_qt_button(ecs* world, entity canvas) {
    const entity next = zox_get_child_by_id_recursive(world, canvas, zox_id(DialogueButton));
    const entity footer = zox_valid(next) ? zox_get_parent(world, next) : 0;
    entity button = 0;
    iter it = zox_children(world, footer);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count && !button; i++) {
            const entity e = it.entities[i];
            button = zox_has(e, DialogueButton) && !zox_getv(e, Invisible) ? e : 0;
        }
    }
    return button;
}

// the right ray on the dialogue's shown button, RT clicks it (held a few frames, then let go)
static inline void zox_tst_xr_qt_press(ecs* world, entity canvas) {
    const entity button = zox_tst_xr_qt_button(world, canvas);
    if (!zox_valid(button) || !zox_valid(zox_get_parent_by_id(world, button, zox_id(Canvas3)))) {
        zox_tst_xr_qt_click = 0;
        return;
    }
    zox_tst_xr_qt_aim(world, button);
    zox_tst_xr_qt_click = zox_tst_xr_menu_ray_target(world) == button ? zox_tst_xr_qt_click + 1 : 0;
    xr_script_buttons[zox_btn_rt] = zox_tst_xr_qt_click >= 3 && zox_tst_xr_qt_click < 6;
    if (zox_tst_xr_qt_click == 5) {
        zox_tst_xr_qt_clicks++;
    }
    if (zox_tst_xr_qt_click > 30) {
        zox_tst_xr_qt_click = 0;      // clicked, still there: again
    }
}

byte zox_tst_xr_qt_ready(ecs* world) {
    if (zox_tst_xr_play_stage < 3) {
        zox_tst_xr_play_ready(world);
        return 0;
    }
    const entity character = xr_body_character(world);
    if (!zox_valid(character) || !xr_body_head(world, xr_camera)) {
        zox_tst_waiting = "the xr camera on the character's head";
        return 0;
    }
    const entity left = xr_controllers[xr_hand_left];
    const entity canvas = zox_get_link(world, zox_players[0], CanvasLink);
    const int f = ++zox_tst_xr_qt_frames;
    zox_tst_progress(zox_tst_xr_qt_stage * 10000 + f);
    xr_script_buttons[zox_btn_lt] = 0;
    xr_script_buttons[zox_btn_rt] = 0;
    if (zox_tst_xr_qt_stage >= 2) {
        zox_tst_xr_qt_turned += looking_at(world, character) != 0;
        zox_tst_xr_qt_npc_looked |= looking_at(world, zox_tst_xr_qt_npc) == character;
    }
    switch (zox_tst_xr_qt_stage) {
        case 0:
            zox_tst_waiting = "a quest giver";
            if (f == 1) {
                xr_navigator_set(world, 0);
            }
            xr_script_head_euler = (float3) { -0.5f, 0, 0 };
            if (f > 30 && !zox_tst_xr_qt_npc) {
                zox_tst_xr_qt_npc = zox_tst_qd_make_npc(world, character);
            }
            if (zox_valid(zox_tst_xr_qt_npc) && zox_valid(zox_tst_qd_quest(world, zox_tst_xr_qt_npc))) {
                zox_add(zox_tst_xr_qt_npc, DisableMovement);
                zox_tst_xr_qt_next();
            }
            return f > 600;
        case 1:
            zox_tst_waiting = "the left ray on the npc";
            if (f > 10 && zox_tst_xr_qt_place(world, left)) {
                zox_tst_xr_qt_next();
            }
            return f > 600;
        case 2:
            zox_tst_waiting = "LT on the npc to open its dialogue";
            zox_tst_xr_qt_place(world, left);
            xr_script_buttons[zox_btn_lt] = f >= 5 && f < 9;
            if (zox_valid(zox_get_link(world, character, DialogueProcess))) {
                zox_tst_xr_qt_opened = 1;
                zox_tst_xr_qt_window = zox_get_link(world, zox_get_link(world, character, DialogueProcess), DialogueUI);
                zox_tst_xr_qt_next();
            }
            return f > 300;
        case 3:
            zox_tst_waiting = "the ray clicking through the dialogue";
            zox_tst_xr_qt_navigating += zox_tst_xr_qt_navigator(world);
            if (f <= 90) {
                zox_tst_xr_qt_turn(world, f);
                return 0;
            }
            // the head level: the hand's point is off the head (xr_script_point_place, in its frame)
            xr_script_head_euler = float3_zero;
            if (f > 110) {
                zox_tst_xr_qt_press(world, canvas);
            }
            if (!zox_valid(zox_get_link(world, character, DialogueProcess))) {
                zox_tst_xr_qt_closed = 1;
                xr_script_point_on[xr_hand_right] = 0;
                zox_tst_xr_qt_next();
            }
            return f > 2400;
        case 4: {
            zox_tst_waiting = "the dialogue gone";
            const entity label = zox_get_link(world, zox_tst_xr_qt_npc, NameLabelLink);
            if (!zox_valid(zox_tst_xr_qt_window) && zox_valid(label)) {
                zox_tst_xr_qt_label_after = zox_getv(label, UITrail).y;
                return 1;
            }
            return f > 300;
        }
    }
    return 0;
}

void zox_tst_xr_qt_check(ecs* world) {
    const entity character = xr_body_character(world);
    const entity quest = zox_valid(zox_tst_xr_qt_npc) ? zox_tst_qd_quest(world, zox_tst_xr_qt_npc) : 0;
    zox_log("[tst] xr_talk: [%i] clicks, the player's head turned [%i] frames", zox_tst_xr_qt_clicks, zox_tst_xr_qt_turned);
    zox_log("[tst] xr_talk: the dialogue [%.2f %.2f %.2f] off the npc's head, moved [%.3f] as the head turned",
        zox_tst_xr_qt_over.x, zox_tst_xr_qt_over.y, zox_tst_xr_qt_over.z, zox_tst_xr_qt_drift);
    zox_tst_check(zox_valid(zox_tst_xr_qt_npc), "no quest giver");
    zox_tst_check(zox_tst_xr_qt_opened, "LT on the npc didn't open its dialogue");
    zox_tst_check(zox_tst_xr_qt_closed, "the dialogue didn't close after its lines and Accept");
    zox_tst_check(zox_valid(quest) && zox_valid(get_user_quest(world, character, quest)), "Accept didn't give the quest");
    zox_tst_check(!zox_tst_xr_qt_turned, "the xr player's head turned to the npc [%i] frames", zox_tst_xr_qt_turned);
    zox_tst_check(zox_tst_xr_qt_npc_looked, "the npc never looked at the xr player");
    zox_tst_check(!zox_tst_xr_qt_navigating, "a navigator was on [%i] frames of the dialogue", zox_tst_xr_qt_navigating);
    zox_tst_check(zox_tst_xr_qt_drift >= 0 && zox_tst_xr_qt_drift < 0.01f,
        "the dialogue moved [%.3f]m off the npc's head as the player's head turned", zox_tst_xr_qt_drift);
    zox_tst_check(zox_tst_xr_qt_over.y > 0, "the dialogue [%.2f]m over the npc's head, not above it", zox_tst_xr_qt_over.y);
    zox_tst_check(zox_tst_xr_qt_label_frames && zox_tst_xr_qt_label_over == zox_tst_xr_qt_label_frames,
        "the name label over the dialogue [%i] of [%i] frames", zox_tst_xr_qt_label_over, zox_tst_xr_qt_label_frames);
    zox_tst_check(fabsf(zox_tst_xr_qt_label_after - name_trail_offset) < 0.001f, "the name label [%.3f]m over the head after, not [%.3f]",
        zox_tst_xr_qt_label_after, name_trail_offset);
}

void zox_tsts_xr_talk(ecs* world) {
    zox_tst_add("xr_talk", zox_tst_xr_qt_ready, zox_tst_xr_qt_check, 240);
    zox_tst_set_setup("xr_talk", zox_tst_xr_sim_setup, 1);
}
