// tst: hold_animation, a generic HoldToClick button visibly fills halfway through a touch hold
//  - compares real rendered frames before and during the hold, then releases and checks the bar is removed
static entity zox_tst_ha_canvas, zox_tst_ha_button, zox_tst_ha_player;
static int zox_tst_ha_stage;
static double zox_tst_ha_dt;

static byte zox_tst_hold_animation_ready(ecs* world) {
    zox_tst_progress(zox_tst_ha_stage);
    if (zox_tst_ha_stage == 0) {
        zox_tst_ha_canvas = zox_tst_ui_fixture_canvas(world);
        if (!zox_tst_ha_canvas) {
            return 0;
        }
        zox_tst_ha_button = spawn_uic(world, prefab_button, zox_tst_ha_canvas, float2_half, int2_zero,
            (int2) { 96, 64 }, (int2) { 96, 64 }, zox_tst_ui_red, zox_tst_ui_red);
        zox_add(zox_tst_ha_button, HoldToClick);
        zox_tst_ha_player = zox_new();
        zox_setv(zox_tst_ha_player, DeviceMode, zox_device_mode_touchscreen);
    } else if (zox_tst_ha_stage == 1) {
        if (!zox_getv(zox_tst_ha_button, TextureGPULink) || zox_has(zox_tst_ha_button, TextureDirty)) {
            return 0;
        }
        zox_tst_ui_capture("hold_before.bmp");
    } else if (zox_tst_ha_stage == 2) {
        if (zox_screenshot_request[0]) {
            return 0;
        }
        on_element_pressed(world, zox_tst_ha_player, zox_tst_ha_button);
        zox_set_enabled(hold_click_system, 0);
    } else if (zox_tst_ha_stage == 3) {
        const entity bar = hold_progress_bar(world, zox_tst_ha_button);
        zox_tst_check(zox_valid(bar), "no hold progress bar appeared");
        if (!zox_valid(bar)) {
            return 1;
        }
        if (!zox_getv(bar, TextureGPULink) || zox_has(bar, Initialize) || zox_has(bar, PreInitialize) ||
            zox_has(bar, TextureDirty) || zox_has(bar, MeshDirty))
        {
            return 0;
        }
        zox_tst_ha_dt = zox_delta_time;
        zox_setv(zox_tst_ha_button, HoldTime, 0);
        zox_delta_time = ui_hold_click_delay * 0.5f;
        zox_run(world, zox_id(hold_click_system));
        zox_delta_time = zox_tst_ha_dt;
        zox_set_enabled(hold_click_system, 0);
        zox_tst_check(fabsf(zox_getv(bar, BarLevel) - 0.5f) < 0.001f, "the hold bar isn't half full");
    } else if (zox_tst_ha_stage == 4) {
        const entity bar = hold_progress_bar(world, zox_tst_ha_button);
        const entity front = zox_valid(bar) ? zox_get_child_by_id(world, bar, zox_id(BarFront)) : 0;
        if (!zox_valid(bar) || !zox_valid(front) || zox_has(bar, MeshDirty) || zox_has(bar, TextureDirty) ||
            zox_getv(front, LayoutSize).x != zox_getv(zox_tst_ha_button, LayoutSize).x / 2)
        {
            return 0;
        }
        CanvasViewport viewport;
        if (get_canvas_viewport(world, zox_tst_ha_canvas, &viewport)) {
            const int4 button_bounds = get_element_pointer_bounds(world, &viewport, zox_tst_ha_button,
                zox_getv(zox_tst_ha_button, Position2), zox_getv(zox_tst_ha_button, LayoutSize));
            const int4 bar_bounds = get_element_pointer_bounds(world, &viewport, bar, zox_getv(bar, Position2), zox_getv(bar, LayoutSize));
            zox_tst_check(bar_bounds.x >= button_bounds.x && bar_bounds.y <= button_bounds.y &&
                bar_bounds.z >= button_bounds.z && bar_bounds.w <= button_bounds.w,
                "the hold fill spills outside its icon");
        }
        zox_tst_ui_capture("hold_after.bmp");
    } else if (zox_tst_ha_stage == 5) {
        if (zox_screenshot_request[0]) {
            return 0;
        }
        int2 before_size, after_size;
        byte* before = zox_load_bmp(zox_tst_path("hold_before.bmp"), &before_size);
        byte* after = zox_load_bmp(zox_tst_path("hold_after.bmp"), &after_size);
        int changed = 0, progress_pixels = 0;
        if (before && after && int2_equals(before_size, after_size)) {
            for (int i = 0; i < before_size.x * before_size.y; i++) {
                changed += zox_tst_pixel_difference(before + i * 3, after + i * 3) > 24;
                progress_pixels += after[i * 3] < 160 && after[i * 3 + 1] > 80 && after[i * 3 + 2] > 80;
            }
        }
        zox_log("[tst] hold_animation: [%i] pixels changed at half hold, [%i] bright progress pixels", changed, progress_pixels);
        zox_tst_check(changed > 100, "the half-held button has no visible animation [%i]", changed);
        zox_tst_check(progress_pixels > 100, "the half-held button has no bright progress fill [%i]", progress_pixels);
        free(before);
        free(after);
        zox_set_enabled(hold_click_system, 1);
        on_element_press_released(world, zox_tst_ha_player, zox_tst_ha_button);
    } else {
        return !zox_valid(hold_progress_bar(world, zox_tst_ha_button));
    }
    zox_tst_ha_stage++;
    return 0;
}

static void zox_tst_hold_animation_check(ecs* world) {
    (void) world;
    zox_set_enabled(hold_click_system, 1);
    zox_tst_ui_fixture_check(world);
}
