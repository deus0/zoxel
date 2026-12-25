// game test: npc_talk (bsh/game_tests/run.sh npc_talk), talking to an npc as a player does: aimed at it, a right click,
//  then its gamepad's Next selected automatically and A pressed till the dialogue ends
//  - an npc held ahead of the player (a quarter turn on while a wall's in the way) at eye height, the player turned to it, its camera level, first person
//  - its right click is the trigger set (TriggerActionB, as touch's Speak): the fake mouse's right button never reached
//    player3d_trigger_system (todo: find why, then press it)
//  - the right click opens its dialogue window (DialogueUI on the player's canvas), the player in dialogue
//  - each line typed out: its Next button shown (or its choices, the first taken), clicked with the fake mouse's left button, till the window closes
//  - then: the player playing again, the game still running (right clicking an npc crashed, 2026-11-28: the dialogue
//    window's first layout came before its text's components, dialogue_ui_layout_event)
//  - coop_npc_talk: the same input and dialogue flow with player two talking to player one (split screen set by setup)
//    (the selected player's own CharacterLink, camera and canvas: the shared helpers default to player one)
//  - run: bash bsh/game_tests/run.sh npc_talk (not in tst.sh all), or coop_npc_talk
#define zox_tst_talk_max_lines 12
int zox_tst_talk_stage = 0;
int zox_tst_talk_frames = 0;
int zox_tst_talk_click = 0;
int zox_tst_talk_lines = 0;
int zox_tst_talk_navigation_errors = 0;
entity zox_tst_talk_npc = 0;
float3 zox_tst_talk_place;
byte zox_tst_talk_player_index = 0;

static inline void zox_tst_talk_coop_setup(void) {
    zox_tst_talk_player_index = 1;
    is_split_screen = 1;
}

static inline void zox_tst_talk_next() {
    zox_tst_talk_stage++;
    zox_tst_talk_frames = 0;
}

// the npc held ahead, the player turned to it and looking level (as dialogue_aim)
static inline void zox_tst_talk_hold(ecs* world, entity character, entity camera) {
    // its middle at eye height: the level view's ray meets it, whatever its size
    zox_tst_talk_place.y = zox_getv(camera, Position3D).y;
    zox_setv(zox_tst_talk_npc, Position3D, zox_tst_talk_place);
    if (zox_has(zox_tst_talk_npc, Velocity3D)) {
        zox_setv(zox_tst_talk_npc, Velocity3D, float3_zero);
    }
    const float3 toward = float3_sub(zox_tst_talk_place, zox_getv(character, Position3D));
    if (toward.x * toward.x + toward.z * toward.z > 0.0001f) {
        zox_setv(character, Rotation3D, quaternion_from_axis_angle(float3_up, atan2f(toward.x, toward.z)));
    }
    zox_setv(camera, LocalRotation3D, euler_to_quaternion((float3) { 0, is_camera_positive_z ? M_PI : 0, 0 }));
}

// the button a line waits on: its first choice, else Next once it shows
static inline entity zox_tst_talk_button(ecs* world, entity ui) {
    const entity next = zox_get_child_by_id_recursive(world, ui, zox_id(DialogueButton));
    if (!zox_valid(next)) {
        return 0;
    }
    entity shown = 0;
    iter it = zox_children(world, zox_get_parent(world, next));
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity e = it.entities[i];
            if (zox_has(e, DialogueButton) && !zox_has(e, Invisible) && (!shown || (zox_get_link(world, e, NodeLink) &&
                (!zox_get_link(world, shown, NodeLink) || e < shown)))) {
                shown = e;
            }
        }
    }
    return shown;
}

byte zox_tst_npc_talk_ready(ecs* world) {
    if (!zox_tst_player_spawn_ready(world) || (zox_tst_talk_player_index && players_playing <= zox_tst_talk_player_index)) {
        return 0;
    }
    const entity player = zox_players[zox_tst_talk_player_index];
    if (!zox_valid(player)) {
        return 0;
    }
    const entity canvas = zox_get_link(world, player, CanvasLink);
    const entity character = zox_get_link(world, player, CharacterLink);
    const entity skeleton = get_skeleton(world, character);
    const entity head = zox_valid(skeleton) ? zox_get_link(world, skeleton, HeadBoneLink) : 0;
    const entity camera = zox_valid(head) ? zox_get_child_by_id(world, head, zox_id(Camera)) : 0;
    const entity ui = zox_valid(canvas) ? zox_get_child_by_id(world, canvas, zox_id(DialogueUI)) : 0;
    zox_tst_talk_frames++;
    memset(zox_tst_pad_held, 0, sizeof(zox_tst_pad_held));
    zox_tst_progress(zox_tst_talk_stage * 1000 + zox_tst_talk_lines * 100 + zox_tst_talk_frames);
    switch (zox_tst_talk_stage) {
        case 0: {
            zox_tst_waiting = "playing, first person, and a talking npc";
            if (!zox_valid(camera) || zox_getv(player, PlayerState) != zox_player_state_playing ||
                zox_getv(zox_get_link(world, player, CameraLink), CameraState) != zox_camera_state_first_person) {
                return 0;
            }
            if (zox_tst_talk_player_index) {
                zox_tst_talk_npc = zox_get_link(world, zox_players[0], CharacterLink);
            } else {
                ecs_iter_t it = ecs_each_id(world, zox_id(Npc));
                while (ecs_each_next(&it)) {
                    for (int i = 0; i < it.count && !zox_tst_talk_npc; i++) {
                        const entity npc = it.entities[i];
                        if (!zox_has(npc, Dead) && !zox_has(npc, MeshFadeOut) && zox_valid(zox_get_link(world, npc, Dialogue))) {
                            zox_tst_talk_npc = npc;
                        }
                    }
                }
            }
            if (!zox_valid(zox_tst_talk_npc) || !zox_valid(zox_get_link(world, zox_tst_talk_npc, Dialogue))) {
                return 0;
            }
            zox_tst_pad = zox_tst_spawn_pad(world, player);
            zox_remove(zox_tst_pad, Disabled);
            zox_setv(player, DeviceMode, zox_device_mode_gamepad);
            player_state_navigators(world, player, zox_player_state_playing);
            // ahead of the player, near enough to reach
            const float3 forward = float4_rotate_float3(zox_getv(character, Rotation3D), (float3) { 0, 0, 1 });
            zox_tst_talk_place = float3_add(zox_getv(character, Position3D), float3_scale(forward, 1.0f));
            zox_tst_talk_next();
            return 0;
        }
        case 1:
            zox_tst_waiting = "the npc held ahead, the player aimed at it";
            zox_tst_talk_hold(world, character, camera);
            // the player's ray on the npc, as dialogue_begin_system needs it (a 240 frame cap: the click's stage says)
            const RaycastVoxelData* ray = raycast_of(world, character);
            if ((ray->result != rayhit_character || ray->chunk != zox_tst_talk_npc) && zox_tst_talk_frames < 240) {
                if (zox_tst_talk_frames % 60 == 0) {
                    // a wall in the way: a quarter turn, held there instead
                    const float3 body = zox_getv(character, Position3D);
                    const float3 side = float3_sub(zox_tst_talk_place, body);
                    zox_tst_talk_place = float3_add(body, (float3) { side.z, 0, -side.x });
                }
                return 0;
            }
            zox_log("[tst] aimed after [%i] frames: hit [%i], on [%s], wants [%s], combat [%i]", zox_tst_talk_frames, ray->result,
                zox_getn(ray->chunk), zox_getn(zox_tst_talk_npc), zox_getv(zox_tst_talk_npc, CombatState));
            zox_tst_talk_next();
            return 0;
        case 2:
            // a right click's trigger, as the touch Speak button sets it (button_event_speak), every half second
            zox_tst_waiting = "a right click on the npc to open its dialogue";
            zox_tst_talk_hold(world, character, camera);
            if (zox_tst_talk_frames % 30 == 1) {
                zox_setv(character, TriggerActionB, 1);
            }
            if (!ui) {
                return zox_tst_talk_frames > 240;
            }
            zox_tst_check(zox_getv(player, PlayerState) != zox_player_state_playing, "talking, the player is still playing");
            zox_tst_talk_next();
            return 0;
        case 3: {
            // each line: Next, or its first choice, is selected once it shows, A pressed and released
            zox_tst_waiting = "the dialogue's Next or choice selected and pressed, till it closes";
            if (!ui) {
                zox_tst_talk_next();
                return 0;
            }
            const entity next = zox_tst_talk_button(world, ui);
            if (!next) {
                return 0;
            }
            if (!zox_tst_talk_click) {
                // the pad moves to a button just shown in a few frames: not there by then, it's stuck
                static int moving = 0;
                const byte on = zox_has(zox_tst_pad, Navigator) && zox_getv(zox_tst_pad, Target) == next;
                if (!on && ++moving < 15) {
                    return 0;
                }
                zox_log("[tst] a line waits on [%s], the pad on [%s] after [%i] frames",
                    zox_get_link(world, next, NodeLink) ? "a choice" : "Next", on ? "it" : "something else", moving);
                zox_tst_talk_navigation_errors += !on;
                moving = 0;
            }
            zox_tst_pad_held[zox_btn_a] = zox_tst_talk_click >= 2 && zox_tst_talk_click < 6;
            if (++zox_tst_talk_click < 6) {
                return 0;
            }
            zox_tst_talk_click = 0;
            zox_tst_talk_lines++;
            zox_tst_talk_frames = 0;
            return zox_tst_talk_lines > zox_tst_talk_max_lines;
        }
        case 4:
            zox_tst_waiting = "playing again";
            return zox_getv(player, PlayerState) == zox_player_state_playing;
    }
    return 1;
}

void zox_tst_npc_talk_check(ecs* world) {
    zox_tst_check(zox_tst_talk_npc, "no npc to talk to");
    zox_tst_check(!zox_tst_talk_navigation_errors, "[%i] dialogue lines had a disabled navigator or Next unselected",
        zox_tst_talk_navigation_errors);
    zox_tst_check(zox_tst_talk_stage >= 3, "the right click opened no dialogue (stage [%i])", zox_tst_talk_stage);
    zox_tst_check(zox_tst_talk_lines >= 1 && zox_tst_talk_lines <= zox_tst_talk_max_lines,
        "[%i] lines clicked through", zox_tst_talk_lines);
    zox_tst_check(zox_tst_talk_stage == 4 &&
        zox_getv(zox_players[zox_tst_talk_player_index], PlayerState) == zox_player_state_playing,
        "the dialogue didn't end back in play (stage [%i])", zox_tst_talk_stage);
    (void) world;
}
