// tst: xr_taskbar, in a game on the simulator Y opens the game menus, a hand's ray clicks each taskbar tab (its icon)
//  with its trigger, twice: its window opens or closes each click, nothing crashes (XR play test: a click on the
//  taskbar crashed); the ray comes to each tab straight off an open window, the trigger pressed as a player does
//  - opening one closes the game window open before it (one at a time in VR), its huds stay
//  - xr_taskbar: the right ray and RT, the navigator off (the rays' default); its ray, moved off a window, kept that
//    window as its canvas (a link of many, the first read), its clicks lost on the tabs
//  - xr_talk_taskbar: after xr_talk's talk, the npc beside the player: its marker, nearer, took the ray off the tabs
//  - xr_nav_taskbar: the left ray and LT, the navigator on (L3 R3): LT on a tab clicked it and stepped the taskbar
//    too (huds/sys/navigator.c), its window toggled twice
//  - run: bash bsh/game_tests/run.sh xr_taskbar
int zox_tst_xr_tb_stage = 0;
int zox_tst_xr_tb_frames = 0;
byte zox_tst_xr_tb_hand = xr_hand_right;
byte zox_tst_xr_tb_talk = 0;        // xr_talk_taskbar: talked to an npc first (xr_talk's flow)
byte zox_tst_xr_tb_talked = 0;
byte zox_tst_xr_tb_nav = 0;         // xr_nav_taskbar: the navigator on
int zox_tst_xr_tb_tab = 0;          // the click (two a tab): its tab, its frame's ChildIndex, is half it
int zox_tst_xr_tb_tabs = 0;         // the taskbar's tabs, counted as the menus opened
byte zox_tst_xr_tb_was = 0;         // the tab's window open before its click
int zox_tst_xr_tb_clicked = 0;      // clicks with the ray's selection on the tab
int zox_tst_xr_tb_toggled = 0;      // clicks that toggled their tab's window, and only it
int zox_tst_xr_tb_lit = 0;          // the frames lit before the click

// the taskbar's frame at index (ChildIndex) on the 3D huds, its count in count
//  - lit: the frames lit (their uis open)
static inline entity zox_tst_xr_tb_frames_lit(ecs* world, int index, int* count, int* lit) {
    entity found = 0;
    int frames = 0, lits = 0;
    zox_each_begin(TaskbarWindowID);
        if (zox_has(e, ChildIndex) && zox_valid(zox_get_parent_by_id(world, e, zox_id(Canvas3)))) {
            frames++;
            lits += zox_getv(e, ActiveState) != 0;
            found = zox_getv(e, ChildIndex) == index ? e : found;
        }
    zox_each_end();
    if (count) {
        *count = frames;
    }
    if (lit) {
        *lit = lits;
    }
    return found;
}

static inline entity zox_tst_xr_tb_frame(ecs* world, int index, int* count) {
    return zox_tst_xr_tb_frames_lit(world, index, count, NULL);
}

static inline entity zox_tst_xr_tb_icon(ecs* world, entity frame) {
    entity icon = 0;
    iter it = zox_children(world, frame);
    while (zox_children_next(it)) {
        icon = it.count ? it.entities[0] : icon;
    }
    return icon;
}

// a shown window on the player's 3D huds, not the taskbar
static inline entity zox_tst_xr_tb_window(ecs* world) {
    entity found = 0;
    zox_each_begin(Window);
        if (!found && zox_has(e, Canvas3) && canvas3_over_world(world, e) && !zox_has(e, Taskbar) && !zox_has(e, UIClosing)) {
            found = e;
        }
    zox_each_end();
    return found;
}

// what a hand's ray selected (its pointer's)
static inline entity zox_tst_xr_tb_ray_target(ecs* world, byte hand) {
    const entity pointer = zox_get_child_by_id(world, xr_controllers[hand], zox_id(ZevicePointer));
    return zox_valid(pointer) ? zox_getv(pointer, Target) : 0;
}

byte zox_tst_xr_taskbar_ready(ecs* world) {
    if (zox_tst_xr_play_stage < 3) {
        zox_tst_xr_play_ready(world);
        return 0;
    }
    if (zox_tst_xr_tb_talk && !zox_tst_xr_tb_talked) {
        zox_tst_xr_tb_talked = zox_tst_xr_qt_ready(world);
        return 0;
    }
    const entity player = zox_players[0];
    const byte hand = zox_tst_xr_tb_hand;
    const byte trigger = hand == xr_hand_right ? zox_btn_rt : zox_btn_lt;
    const int f = ++zox_tst_xr_tb_frames;
    zox_tst_progress(zox_tst_xr_tb_stage * 100000 + zox_tst_xr_tb_tab * 1000 + f);
    xr_script_buttons[zox_btn_y] = zox_tst_xr_tb_stage == 0 && f >= 30 && f < 34;
    xr_script_buttons[trigger] = 0;
    if (zox_tst_xr_tb_stage == 0) {
        zox_tst_waiting = "Y to open the game menus";
        if (f == 1) {
            xr_navigator_set(world, zox_tst_xr_tb_nav);     // the rays alone, or with the navigator
        }
        if (f > 60 && zox_getv(player, PlayerState) == zox_player_state_paused) {
            zox_tst_xr_tb_frame(world, -1, &zox_tst_xr_tb_tabs);
            zox_tst_xr_tb_stage = 1;
            zox_tst_xr_tb_frames = 0;
        }
        return f > 300;
    }
    if (zox_tst_xr_tb_tab >= zox_tst_xr_tb_tabs * 2) {
        xr_script_point_on[hand] = 0;
        return 1;
    }
    zox_tst_waiting = "a ray clicking a taskbar tab";
    const entity frame = zox_tst_xr_tb_frame(world, zox_tst_xr_tb_tab / 2, NULL);
    const entity icon = zox_tst_xr_tb_icon(world, frame);
    if (!zox_valid(icon)) {
        return f > 300;
    }
    // the ray on an open window, then straight onto the icon (no gap between: as a hand moves up to the taskbar), then
    //  the trigger held 3 frames, as a player clicks: whatever the ray selected
    if (zox_tst_xr_tb_stage == 1) {
        const entity window = zox_tst_xr_tb_window(world);
        if (f <= 15 && zox_valid(window)) {
            zox_tst_xr_hand_aim_point(world, hand, zox_getv(window, Position3D));
            return 0;
        }
        zox_tst_xr_hand_aim(world, hand, icon);
        if (f == 27) {
            zox_tst_xr_tb_was = zox_getv(frame, ActiveState);
            zox_tst_xr_tb_frames_lit(world, -1, NULL, &zox_tst_xr_tb_lit);
            zox_tst_xr_tb_clicked += zox_tst_xr_tb_ray_target(world, hand) == icon;
        }
        xr_script_buttons[trigger] = f >= 27 && f < 30;
        if (f == 30) {
            zox_tst_xr_tb_stage = 2;
            zox_tst_xr_tb_frames = 0;
        }
        return 0;
    }
    if (f == 30) {
        const byte is = zox_getv(frame, ActiveState);
        int lit;
        zox_tst_xr_tb_frames_lit(world, -1, NULL, &lit);
        // closed: one fewer lit; opened: one more, or as many (the one open before closed: one game window at a time)
        zox_tst_xr_tb_toggled += is != zox_tst_xr_tb_was && (is ? lit - zox_tst_xr_tb_lit == 1 || lit == zox_tst_xr_tb_lit :
            zox_tst_xr_tb_lit - lit == 1);
        zox_log("[tst] xr_taskbar: tab [%i] [%s] clicked, its window open [%i] to [%i], tabs lit [%i] to [%i]",
            zox_tst_xr_tb_tab / 2, zox_getn(zox_getv(frame, TaskbarWindowID)), zox_tst_xr_tb_was, is, zox_tst_xr_tb_lit, lit);
        zox_tst_xr_tb_tab++;
        zox_tst_xr_tb_stage = 1;
        zox_tst_xr_tb_frames = 0;
    }
    return 0;
}

void zox_tst_xr_taskbar_check(ecs* world) {
    (void) world;
    const int clicks = zox_tst_xr_tb_tabs * 2;
    zox_tst_check(zox_tst_xr_tb_tabs > 1, "the 3D taskbar had [%i] tabs", zox_tst_xr_tb_tabs);
    zox_tst_check(zox_tst_xr_tb_clicked == clicks, "the ray clicked [%i] of [%i] times", zox_tst_xr_tb_clicked, clicks);
    zox_tst_check(zox_tst_xr_tb_toggled == clicks, "[%i] of [%i] clicks toggled their tab's window (and closed the one open before)", zox_tst_xr_tb_toggled, clicks);
}

void zox_tst_xr_talk_taskbar_setup() {
    zox_tst_xr_sim_setup();
    zox_tst_xr_tb_talk = 1;
}

void zox_tst_xr_nav_taskbar_setup() {
    zox_tst_xr_sim_setup();
    zox_tst_xr_tb_nav = 1;
    zox_tst_xr_tb_hand = xr_hand_left;
}

void zox_tsts_xr_taskbar(ecs* world) {
    zox_tst_add("xr_nav_taskbar", zox_tst_xr_taskbar_ready, zox_tst_xr_taskbar_check, 240);
    zox_tst_set_setup("xr_nav_taskbar", zox_tst_xr_nav_taskbar_setup, 1);
    zox_tst_set_game("xr_nav_taskbar");
    zox_tst_add("xr_talk_taskbar", zox_tst_xr_taskbar_ready, zox_tst_xr_taskbar_check, 240);
    zox_tst_set_setup("xr_talk_taskbar", zox_tst_xr_talk_taskbar_setup, 1);
    zox_tst_set_game("xr_talk_taskbar");
    zox_tst_add("xr_taskbar", zox_tst_xr_taskbar_ready, zox_tst_xr_taskbar_check, 240);
    zox_tst_set_setup("xr_taskbar", zox_tst_xr_sim_setup, 1);
    zox_tst_set_game("xr_taskbar");
}
