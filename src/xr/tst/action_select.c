// tst: xr_action_select, a hand's ray selects an action on the 3D action bar, its grips step it, RT then uses it
//  - in a game on the simulator, play dead given (as /give skill me play_dead: the action bar's first empty slot)
//  - the right ray on its slot's frame, the trigger: it's selected, and the trigger didn't use the action under it
//  - the right grip (RB) steps the selection on one, the left (LB) back
//  - the ray off the bar, the trigger: the character plays dead
//  - run: bash bsh/tst.sh xr_action_select
int zox_tst_xr_sel_stage = 0;
int zox_tst_xr_sel_frames = 0;
int zox_tst_xr_sel_slot = -1;           // play dead's slot
int zox_tst_xr_sel_clicked = -1;        // the selection after the ray's click
int zox_tst_xr_sel_stepped = -1;        // after RB
int zox_tst_xr_sel_back = -1;           // after LB
byte zox_tst_xr_sel_used_on_ui = 0;     // the trigger used an action while the ray was on the bar
byte zox_tst_xr_sel_dead = 0;

static inline void zox_tst_xr_sel_next() {
    zox_tst_xr_sel_stage++;
    zox_tst_xr_sel_frames = 0;
}

// the 3D action bar's frame for a slot
static inline entity zox_tst_xr_sel_frame(ecs* world, int slot) {
    const entity canvas = zox_get_link(world, zox_players[0], CanvasLink);
    const entity grid = get_window_grid(world, zox_get_child_by_id(world, canvas, zox_id(MenuActions)));
    entity frames[zox_children_capacity];
    const uint count = zox_valid(grid) ? zox_get_children(world, grid, frames, zox_children_capacity) : 0;
    for (uint i = 0; i < count; i++) {
        if (zox_has(frames[i], ChildIndex) && (int) zox_getv(frames[i], ChildIndex) == slot) {
            return frames[i];
        }
    }
    return 0;
}

byte zox_tst_xr_action_select_ready(ecs* world) {
    if (zox_tst_xr_play_stage < 3) {
        zox_tst_xr_play_ready(world);
        return 0;
    }
    const entity character = xr_body_character(world);
    if (!zox_valid(character) || !xr_body_head(world, xr_camera)) {
        zox_tst_waiting = "the xr camera on the character's head";
        return 0;
    }
    const int f = ++zox_tst_xr_sel_frames;
    zox_tst_progress(zox_tst_xr_sel_stage * 1000 + f);
    zox_tst_xr_sel_dead |= zox_has(character, PlayingDead);
    switch (zox_tst_xr_sel_stage) {
        case 0: {
            zox_tst_waiting = "play dead given";
            const entity actionbar = zox_get_child_by_id(world, character, zox_id(Actionbar));
            const entity slot = zox_valid(actionbar) ? zox_get_empty_slot(world, actionbar) : 0;
            if (f < 30 || !slot) {
                return f > 600;
            }
            zox_tst_xr_sel_slot = zox_getv(slot, ChildIndex);
            // the command, as the pipe's: me is the first player
            const entity manager = zox_new();
            const entity request = invoke_arg(world, spawn_give_arg(world, manager), 0, "skill me play_dead");
            zox_log("[tst] xr_action_select: /give skill me play_dead [%s]",
                zox_has(request, ArgResultReady) ? zox_get(request, ArgResult)->value : "no reply");
            zox_delete(request);
            zox_delete(manager);
            zox_tst_xr_sel_next();
            return 0;
        }
        case 1: {
            zox_tst_waiting = "the right ray on play dead's frame, the trigger";
            const entity frame = zox_tst_xr_sel_frame(world, zox_tst_xr_sel_slot);
            if (!zox_valid(frame) || f < 20) {
                return 0;
            }
            if (f == 20) {
                xr_navigator_set(world, 0);     // the ray clicks, the navigator's trigger doesn't (fun/controller.c)
                zox_tst_xr_aims_hold();
            } else if (f >= 30) {
                const entity canvas = zox_get_parent_by_id(world, frame, zox_id(Canvas3));
                zox_tst_xr_aim_at(world, xr_hand_right, zox_tst_xr_canvas_point(world, canvas, zox_getv(frame, Position2)));
            }
            xr_script_buttons[zox_btn_rt] = f >= 40 && f < 46;
            zox_tst_xr_sel_used_on_ui |= zox_getv(character, TriggerActionA) != 0;
            if (f > 70) {
                zox_tst_xr_sel_clicked = zox_getv(character, ActionIndex);
                zox_tst_xr_sel_next();
            }
            return 0;
        }
        case 2:
            zox_tst_waiting = "the grips to step the selection";
            xr_script_buttons[zox_btn_rb] = f >= 10 && f < 14;
            xr_script_buttons[zox_btn_lb] = f >= 30 && f < 34;
            if (f == 25) {
                zox_tst_xr_sel_stepped = zox_getv(character, ActionIndex);
            }
            if (f > 50) {
                zox_tst_xr_sel_back = zox_getv(character, ActionIndex);
                xr_sim_script_aims_on = 0;
                zox_tst_xr_sel_next();
            }
            return 0;
        case 3:
            zox_tst_waiting = "the trigger to play dead";
            xr_script_buttons[zox_btn_rt] = f >= 20 && f < 26;
            if (zox_tst_xr_sel_dead || f > 120) {
                xr_script_buttons[zox_btn_rt] = 0;
                return 1;
            }
            return 0;
    }
    return 0;
}

void zox_tst_xr_action_select_check(ecs* world) {
    (void) world;
    zox_log("[tst] xr_action_select: play dead's slot [%i], clicked [%i], RB [%i], LB [%i], dead [%i]", zox_tst_xr_sel_slot,
        zox_tst_xr_sel_clicked, zox_tst_xr_sel_stepped, zox_tst_xr_sel_back, zox_tst_xr_sel_dead);
    zox_tst_check(zox_tst_xr_sel_slot > 0, "play dead wasn't given to a slot past punch's [%i]", zox_tst_xr_sel_slot);
    zox_tst_check(zox_tst_xr_sel_clicked == zox_tst_xr_sel_slot, "the ray's click selected [%i], not play dead's slot [%i]",
        zox_tst_xr_sel_clicked, zox_tst_xr_sel_slot);
    zox_tst_check(!zox_tst_xr_sel_used_on_ui, "the trigger used an action while its ray was on the action bar");
    zox_tst_check(zox_tst_xr_sel_stepped == zox_tst_xr_sel_slot + 1, "RB selected [%i], not [%i]", zox_tst_xr_sel_stepped,
        zox_tst_xr_sel_slot + 1);
    zox_tst_check(zox_tst_xr_sel_back == zox_tst_xr_sel_slot, "LB selected [%i], not [%i]", zox_tst_xr_sel_back, zox_tst_xr_sel_slot);
    zox_tst_check(zox_tst_xr_sel_dead, "the trigger didn't play dead");
}

void zox_tsts_xr_action_select(ecs* world) {
    zox_tst_add("xr_action_select", zox_tst_xr_action_select_ready, zox_tst_xr_action_select_check, 120);
    zox_tst_set_setup("xr_action_select", zox_tst_xr_sim_setup, 1);
    zox_tst_set_game("xr_action_select");
}
