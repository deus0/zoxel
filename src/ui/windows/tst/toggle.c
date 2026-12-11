// tst: window_toggle, windows pop in and out as toggled (player_toggle_ui, ui/fun/pop.c), on the ui fixture's canvas
//  - toggled open: a window pops in (its scale from under a half to 1), with a close button, its open sound counted
//  - toggled again: it pops out (UIClosing); toggled once more while it does: a new one opens (a closing one reads as
//      closed), with its sound
//  - the first is deleted once popped out
//  - waits on its scale and its deletion, not time
static entity zox_tst_wt_first, zox_tst_wt_second;
static uint zox_tst_wt_sounds;
static float zox_tst_wt_scale_min = 1;

static entity zox_tst_wt_spawn(ecs* world, entity player) {
    const entity canvas = zox_get_link(world, player, CanvasLink);
    return spawn_window(world, prefab_window, prefab_body, "Toggle", canvas, int2_zero, (int2) { 160, 100 }, float2_half,
        6, byte2_single(3), &button_event_close_window).x;
}

static byte zox_tst_window_toggle_ready(ecs* world) {
    static entity canvas;
    static int stage;
    zox_tst_progress(stage);
    if (!canvas) {
        canvas = zox_tst_ui_fixture_canvas(world);
        return 0;
    }
    if (stage == 0) {
        zox_tst_wt_sounds = zox_ui_open_sounds;
        zox_tst_wt_first = player_toggle_ui(world, dbg_player, 0, zox_tst_wt_spawn);
        stage = 1;
        return 0;
    }
    const entity first = zox_tst_wt_first;
    if (stage == 1) {
        zox_tst_waiting = "the window to pop in";
        const float scale = zox_valid(first) && zox_has(first, LocalScale1) ? zox_getv(first, LocalScale1) : 0;
        zox_tst_wt_scale_min = float_min(zox_tst_wt_scale_min, scale);
        if (scale < 0.999f) {
            return 0;
        }
        zox_tst_check(zox_tst_wt_scale_min < 0.5f, "it didn't pop in, its scale started at [%.2f]", zox_tst_wt_scale_min);
        zox_tst_check(zox_valid(zox_get_child_by_id_recursive(world, first, zox_id(CloseButton))), "it has no close button");
        zox_tst_check(!player_toggle_ui(world, dbg_player, first, zox_tst_wt_spawn), "toggled again, it opened another");
        zox_tst_check(zox_has(first, UIClosing), "toggled again, it didn't pop out");
        zox_tst_wt_second = player_toggle_ui(world, dbg_player, first, zox_tst_wt_spawn);
        zox_tst_check(zox_valid(zox_tst_wt_second) && zox_tst_wt_second != first, "toggled while popping out, no new one opened");
        stage = 2;
        return 0;
    }
    zox_tst_waiting = "the first window to pop out and be deleted";
    return !zox_valid(first);
}

static void zox_tst_window_toggle_check(ecs* world) {
    (void) world;
    zox_tst_check(!zox_valid(zox_tst_wt_first), "it wasn't deleted after popping out");
    zox_tst_check(zox_valid(zox_tst_wt_second) && !zox_has(zox_tst_wt_second, UIClosing), "the reopened one closed");
    zox_tst_check(zox_ui_open_sounds - zox_tst_wt_sounds == 2, "[%i] open sounds for its 2 openings", zox_ui_open_sounds - zox_tst_wt_sounds);
}
