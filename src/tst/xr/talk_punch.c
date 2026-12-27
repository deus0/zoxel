// tst: xr_talk_punch, after a talk the right trigger punches again (Quest play test: RT didn't attack)
//  - in a game on the simulator, the navigator off (the game's default), a villager held ahead of the head, at its height (its greeting dialogue: of a seed
//    that gives no quest, is_quest_giver, whose choices are xr_talk's)
//  - the left ray on it, LT: its dialogue window opens (3D)
//  - the right ray on the window's Next, RT, till the window's gone: the player playing again
//  - the hands down (their rays off the uis), RT: the character's action A triggered (a punch)
//  - run: bash bsh/tst.sh xr_talk_punch
int zox_tst_xr_talk_stage = 0;
int zox_tst_xr_talk_frames = 0;
entity zox_tst_xr_talk_npc = 0;
byte zox_tst_xr_talk_opened = 0;
byte zox_tst_xr_talk_closed = 0;
byte zox_tst_xr_talk_punched = 0;

static inline void zox_tst_xr_talk_next() {
    zox_tst_xr_talk_stage++;
    zox_tst_xr_talk_frames = 0;
}

static inline entity zox_tst_xr_talk_ui(ecs* world) {
    const entity canvas = zox_get_link(world, zox_players[0], CanvasLink);
    return zox_valid(canvas) ? zox_get_child_by_id(world, canvas, zox_id(DialogueUI)) : 0;
}

// the villager kept ahead of the head, at its height (the left ray up to it passes over the action bar)
static inline void zox_tst_xr_talk_hold(ecs* world, entity character) {
    const float3 head = zox_getv(xr_camera, Position3D);
    const float3 forward = float4_rotate_float3(zox_getv(character, Rotation3D), (float3) { 0, 0, 1 });
    const float3 at = float3_add(head, float3_scale(forward, 1.2f));
    zox_setv(zox_tst_xr_talk_npc, Position3D, at);
    if (zox_has(zox_tst_xr_talk_npc, Velocity3D)) {
        zox_setv(zox_tst_xr_talk_npc, Velocity3D, float3_zero);
    }
}

byte zox_tst_xr_talk_punch_ready(ecs* world) {
    if (zox_tst_xr_play_stage < 3) {
        zox_tst_xr_play_ready(world);
        return 0;
    }
    const entity character = xr_body_character(world);
    if (!zox_valid(character) || !xr_body_head(world, xr_camera)) {
        zox_tst_waiting = "the xr camera on the character's head";
        return 0;
    }
    const int f = ++zox_tst_xr_talk_frames;
    zox_tst_progress(zox_tst_xr_talk_stage * 10000 + f);
    const entity ui = zox_tst_xr_talk_ui(world);
    const entity player = zox_players[0];
    switch (zox_tst_xr_talk_stage) {
        case 0:
            zox_tst_waiting = "a villager with a dialogue";
            if (f == 30) {
                xr_navigator_set(world, 0);     // the game's default: the rays click
                const entity realm = zox_get_link(world, character, RealmLink);
                zox_tst_xr_talk_npc = spawn_character3_npc(world, zox_tst_realm_humanoid(world, realm), realm, local_terrain, 7,
                    0, 0, zox_getv(character, Position3D), quaternion_identity, NULL);
                zox_add(zox_tst_xr_talk_npc, Villager);
            }
            if (f > 30) {
                zox_tst_xr_talk_hold(world, character);
                if (zox_valid(zox_get_link(world, zox_tst_xr_talk_npc, Dialogue))) {
                    zox_tst_xr_aims_hold();
                    zox_tst_xr_talk_next();
                }
            }
            return f > 600;
        case 1:
            zox_tst_waiting = "the left ray on the villager, LT: its dialogue";
            zox_tst_xr_talk_hold(world, character);
            zox_tst_xr_aim_at(world, xr_hand_left, zox_getv(zox_tst_xr_talk_npc, Position3D));
            xr_script_buttons[zox_btn_lt] = f % 40 >= 20 && f % 40 < 26;
            if (zox_valid(ui)) {
                xr_script_buttons[zox_btn_lt] = 0;
                zox_tst_xr_talk_opened = 1;
                zox_tst_xr_talk_next();
            }
            return f > 600;
        case 2: {
            zox_tst_waiting = "the right ray on Next, RT, till the dialogue's gone";
            zox_tst_xr_talk_hold(world, character);
            if (!zox_valid(ui)) {
                xr_script_buttons[zox_btn_rt] = 0;
                if (zox_getv(player, PlayerState) == zox_player_state_playing) {
                    zox_tst_xr_talk_closed = 1;
                    xr_sim_script_aims_on = 0;
                    zox_tst_xr_talk_next();
                }
                return f > 1800;
            }
            const entity next = zox_get_child_by_id_recursive(world, ui, zox_id(DialogueButton));
            const entity canvas = zox_valid(next) ? zox_get_parent_by_id(world, next, zox_id(Canvas3)) : 0;
            if (zox_valid(canvas) && !zox_has(next, Invisible)) {
                zox_tst_xr_aim_at(world, xr_hand_right, zox_tst_xr_canvas_point(world, canvas, zox_getv(next, Position2)));
            }
            xr_script_buttons[zox_btn_rt] = f % 40 >= 20 && f % 40 < 26;
            return f > 1800;
        }
        case 3:
            zox_tst_waiting = "RT to punch";
            xr_script_buttons[zox_btn_rt] = f >= 20 && f < 26;
            zox_tst_xr_talk_punched |= zox_getv(character, TriggerActionA) != 0;
            if (zox_tst_xr_talk_punched || f > 120) {
                xr_script_buttons[zox_btn_rt] = 0;
                return 1;
            }
            return 0;
    }
    return 1;
}

void zox_tst_xr_talk_punch_check(ecs* world) {
    (void) world;
    zox_log("[tst] xr_talk_punch: stage [%i] opened [%i] closed [%i] punched [%i] player state [%i]", zox_tst_xr_talk_stage,
        zox_tst_xr_talk_opened, zox_tst_xr_talk_closed, zox_tst_xr_talk_punched, zox_getv(zox_players[0], PlayerState));
    zox_tst_check(zox_tst_xr_talk_npc, "no villager spawned");
    zox_tst_check(zox_tst_xr_talk_opened, "LT on the villager opened no dialogue");
    zox_tst_check(zox_tst_xr_talk_closed, "RT on Next didn't end the dialogue back in play");
    zox_tst_check(zox_tst_xr_talk_punched, "RT didn't punch after the dialogue");
}

void zox_tsts_xr_talk_punch(ecs* world) {
    zox_tst_add("xr_talk_punch", zox_tst_xr_talk_punch_ready, zox_tst_xr_talk_punch_check, 180);
    zox_tst_set_setup("xr_talk_punch", zox_tst_xr_sim_setup, 1);
    zox_tst_set_game("xr_talk_punch");
}
