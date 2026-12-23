// tst: ui_scale_window, the UI Scale setting follows its window: as big as fits the tighter side, never bigger
//  - an app of its own, no window: a wide one, a phone's held upright, one with a scale picked
//  - run: bash bsh/tst.sh ui_scale_window
static void zox_tst_ui_scale_window_size(ecs* world, entity app, int2 size) {
    zox_setv(app, WindowSize, size);
    zox_remove(app, WindowSizeDirty);
    zox_add(app, WindowSizeDirty);
}

static byte zox_tst_ui_scale_window_ready(ecs* world) {
    const float before = ui_scale;
    const entity app = zox_new();
    zox_setv(app, WindowSize, ((int2) { 1920, 1080 }));
    zox_add(app, App);
    ui_settings(world, app);
    const entity setting = zox_get_child_by_id(world, app, zox_id(SettingUIScale));
    if (!zox_valid(setting)) {
        zox_tst_check(0, "the app has no UI Scale setting");
        return 1;
    }
    const float wide = zox_getv(setting, SettingFloat);
    zox_tst_check(ui_scale == wide && wide == zox_getv(setting, SettingFloatBounds).y, "a wide window's scale is [%f]", wide);
    // a phone's: it fits across, its scale too
    zox_tst_ui_scale_window_size(world, app, (int2) { 390, 844 });
    const float upright = zox_getv(setting, SettingFloat);
    zox_tst_check(upright < wide && upright * ui_scale_side <= 390, "[%f] is too big for 390 pixels", upright);
    zox_tst_check(ui_scale == upright, "the uis' scale is [%f], not the setting's [%f]", ui_scale, upright);
    // turned on its side: the same
    zox_tst_ui_scale_window_size(world, app, (int2) { 844, 390 });
    zox_tst_check(zox_getv(setting, SettingFloat) == upright, "a turned phone's scale is another, [%f]", ui_scale);
    // one picked stays while it fits
    zox_tst_ui_scale_window_size(world, app, (int2) { 1920, 1080 });
    zox_setv(setting, SettingFloat, 2);
    zox_tst_ui_scale_window_size(world, app, (int2) { 1280, 720 });
    zox_tst_check(zox_getv(setting, SettingFloat) == 2, "the scale picked became [%f]", zox_getv(setting, SettingFloat));
    zox_tst_ui_scale_window_size(world, app, (int2) { 390, 844 });
    zox_tst_check(zox_getv(setting, SettingFloat) == upright, "the scale picked is too big, [%f]", zox_getv(setting, SettingFloat));
    zox_delete(app);
    ui_scale = before;
    return 1;
}

static void zox_tst_ui_scale_window_check(ecs* world) {
    (void) world;
}
