// tst: hold_click, touch item taps select without transfer, a hold clicks, action taps and mouse input still click
static int zox_tst_hold_clicks;
static entity zox_tst_hold_player;
static entity zox_tst_hold_element;
static entity zox_tst_hold_raycaster;
static double zox_tst_hold_dt;

static void zox_tst_hold_event(ecs* world, ClickEventData data) {
    (void) world;
    (void) data;
    zox_tst_hold_clicks++;
}

static byte zox_tst_hold_click_ready(ecs* world) {
    static int stage;
    zox_tst_progress(stage);
    if (stage == 0) {
        zox_tst_hold_dt = zox_delta_time;
        zox_tst_hold_player = zox_new();
        zox_setv(zox_tst_hold_player, DeviceMode, zox_device_mode_touchscreen);
        zox_tst_hold_element = zox_new();
        zox_add(zox_tst_hold_element, Element);
        zox_add(zox_tst_hold_element, Clickable);
        zox_add(zox_tst_hold_element, ClickOnPress);
        zox_add(zox_tst_hold_element, HoldToClick);
        zox_setv(zox_tst_hold_element, ClickState, zox_click_state_none);
        zox_setv(zox_tst_hold_element, ClickEvent, &zox_tst_hold_event);
        on_element_pressed(world, zox_tst_hold_player, zox_tst_hold_element);
        zox_tst_check(zox_has(zox_tst_hold_element, Holding), "touching an item did not start its hold");
    } else if (stage == 1) {
        zox_tst_check(zox_tst_hold_clicks == 0, "touching an item clicked before the hold");
        const entity bar = hold_progress_bar(world, zox_tst_hold_element);
        zox_tst_check(zox_valid(bar), "holding an item did not show its 2D progress");
        zox_setv(zox_tst_hold_element, HoldTime, 0);
        zox_delta_time = ui_hold_click_delay * 0.5f;
        zox_run(world, zox_id(hold_click_system));
        zox_tst_check(zox_valid(bar) && fabsf(zox_getv(bar, BarLevel) - 0.5f) < 0.001f,
            "half a hold shows [%.2f] progress, not half", zox_valid(bar) ? zox_getv(bar, BarLevel) : -1);
        zox_run(world, zox_id(hold_click_system));
    } else if (stage == 2) {
        zox_tst_check(zox_tst_hold_clicks == 1 && !zox_has(zox_tst_hold_element, Holding),
            "the completed hold produced [%i] clicks", zox_tst_hold_clicks);
        zox_tst_check(!zox_valid(hold_progress_bar(world, zox_tst_hold_element)),
            "the completed hold left its progress bar behind");
        on_element_pressed(world, zox_tst_hold_player, zox_tst_hold_element);
        on_element_press_released(world, zox_tst_hold_player, zox_tst_hold_element);
    } else if (stage == 3) {
        zox_tst_check(zox_tst_hold_clicks == 1, "a quick item tap clicked instead of leaving its tooltip selected");
        zox_add(zox_tst_hold_element, ClickOnTap);
        zox_setv(zox_tst_hold_player, PlayerState, zox_player_state_playing);
        on_element_pressed(world, zox_tst_hold_player, zox_tst_hold_element);
        zox_tst_check(!zox_has(zox_tst_hold_element, Holding), "an action tap during play started a hold");
        zox_tst_check(zox_has(zox_tst_hold_element, Clicker) && zox_getv(zox_tst_hold_element, Clicker) == zox_tst_hold_player,
            "an action tap lost its clicker");
        on_element_press_released(world, zox_tst_hold_player, zox_tst_hold_element);
    } else if (stage == 4) {
        zox_tst_check(zox_tst_hold_clicks == 2, "an action's quick tap produced [%i] total clicks", zox_tst_hold_clicks);
        zox_setv(zox_tst_hold_player, PlayerState, zox_player_state_paused);
        zox_add(zox_tst_hold_element, SilentHold);
        on_element_pressed(world, zox_tst_hold_player, zox_tst_hold_element);
        zox_tst_check(zox_has(zox_tst_hold_element, Holding) && !hold_progress_bar(world, zox_tst_hold_element),
            "a silent menu hold did not start cleanly");
        on_element_press_released(world, zox_tst_hold_player, zox_tst_hold_element);
        on_element_pressed(world, zox_tst_hold_player, zox_tst_hold_element);
        zox_tst_hold_raycaster = zox_new();
        zox_setv(zox_tst_hold_raycaster, Target, zox_tst_hold_element);
        raycaster_select_element(world, zox_tst_hold_raycaster, 0);
        zox_run(world, zox_id(hold_click_system));
    } else if (stage == 5) {
        zox_tst_check(zox_tst_hold_clicks == 2 && !zox_has(zox_tst_hold_element, Holding),
            "moving off the element did not cancel its hold");
        zox_setv(zox_tst_hold_player, DeviceMode, zox_device_mode_keyboardmouse);
        on_element_pressed(world, zox_tst_hold_player, zox_tst_hold_element);
    } else {
        zox_tst_check(zox_tst_hold_clicks == 3, "the mouse's immediate click produced [%i] total clicks", zox_tst_hold_clicks);
        return 1;
    }
    stage++;
    return 0;
}

static void zox_tst_hold_click_check(ecs* world) {
    zox_delta_time = zox_tst_hold_dt;
    zox_delete(zox_tst_hold_player);
    zox_delete(zox_tst_hold_element);
    zox_delete(zox_tst_hold_raycaster);
}

void zox_tsts_interaction_hold(ecs* world) {
    (void) world;
    zox_tst_add("hold_click", zox_tst_hold_click_ready, zox_tst_hold_click_check, 30);
    zox_tst_set_setup("hold_click", NULL, 1);
}
