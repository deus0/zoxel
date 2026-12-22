// settings: /set and /toggle (set_setting_arg_event) on settings of each kind, headless (the terminal's ui over them
//  is huds' terminal_args)

static const char* zox_tst_setting_run(ecs* world, entity arg, const char* text) {
    const entity request = invoke_arg(world, arg, 0, text);
    static char result[128];
    const ArgResult* reply = zox_get(request, ArgResult);
    snprintf(result, sizeof(result), "%s", reply && zox_has(request, ArgResultReady) ? reply->value : "");
    zox_delete(request);
    return result;
}

static byte zox_tst_settings_ready(ecs* world) {
    (void) world;
    return 1;
}

static void zox_tst_settings_args_check(ecs* world) {
    const entity manager = zox_new();
    const entity fog = spawn_setting_float(world, manager, "Fog", 0.5f, (float2) { 0, 1 });
    const entity grass = spawn_setting_byte(world, manager, "Grass Animation", 0);
    const entity lod = spawn_setting_byte_slider(world, manager, "Lod", 2, (byte2) { 1, 4 });
    const entity gone = spawn_setting_float(world, manager, "Gone", 0.5f, (float2) { 0, 1 });
    zox_add(gone, SettingUnsupported);
    spawn_toggle_setting_arg(world, manager);
    const entity set_fog = find_arg(world, manager, "fog");
    const entity set_grass = find_arg(world, manager, "grass-animation");
    const entity set_lod = find_arg(world, manager, "lod");
    const entity set_gone = find_arg(world, manager, "gone");
    const entity toggle = find_arg(world, manager, "toggle");
    zox_tst_check(set_fog && set_grass && set_lod && set_gone && toggle, "a setting's arg is missing (its name lowered, spaces dashed)");
    if (!set_fog || !set_grass || !set_lod || !set_gone || !toggle) {
        zox_delete(manager);
        return;
    }
    const char* reply = zox_tst_setting_run(world, set_fog, "0.25");
    zox_tst_check(!strcmp(reply, "Setting updated") && zox_getv(fog, SettingFloat) == 0.25f && zox_has(fog, Refresh),
        "/set fog 0.25 gave [%s], fog [%f]", reply, zox_getv(fog, SettingFloat));
    reply = zox_tst_setting_run(world, set_fog, "2");
    zox_tst_check(zox_getv(fog, SettingFloat) == 0.25f && strstr(reply, "bounds"), "/set fog 2, out of [0 1], gave [%s], fog [%f]",
        reply, zox_getv(fog, SettingFloat));
    reply = zox_tst_setting_run(world, set_fog, "0.3x");
    zox_tst_check(!strcmp(reply, "Expected one finite number") && zox_getv(fog, SettingFloat) == 0.25f, "/set fog 0.3x gave [%s]", reply);
    reply = zox_tst_setting_run(world, set_lod, "2.5");
    zox_tst_check(zox_getv(lod, SettingByte) == 2 && strstr(reply, "integer"), "/set lod 2.5 gave [%s], lod [%i]", reply, zox_getv(lod, SettingByte));
    reply = zox_tst_setting_run(world, set_lod, "5");
    zox_tst_check(zox_getv(lod, SettingByte) == 2 && strstr(reply, "bounds"), "/set lod 5, out of [1 4], gave [%s]", reply);
    reply = zox_tst_setting_run(world, set_lod, "4");
    zox_tst_check(zox_getv(lod, SettingByte) == 4 && !strcmp(reply, "Setting updated"), "/set lod 4 gave [%s], lod [%i]", reply, zox_getv(lod, SettingByte));
    reply = zox_tst_setting_run(world, toggle, "grass-animation");
    zox_tst_check(zox_getv(grass, SettingByte) == 1 && !strcmp(reply, "Setting on"), "/toggle grass-animation gave [%s]", reply);
    reply = zox_tst_setting_run(world, toggle, "grass-animation");
    zox_tst_check(zox_getv(grass, SettingByte) == 0 && !strcmp(reply, "Setting off"), "the second /toggle gave [%s]", reply);
    reply = zox_tst_setting_run(world, toggle, "fog");
    zox_tst_check(!strcmp(reply, "This setting takes a value. Use /set") && zox_getv(fog, SettingFloat) == 0.25f, "/toggle fog gave [%s]", reply);
    reply = zox_tst_setting_run(world, toggle, "nothing");
    zox_tst_check(!strcmp(reply, "Unknown setting. Type /help"), "/toggle nothing gave [%s]", reply);
    reply = zox_tst_setting_run(world, toggle, "");
    zox_tst_check(!strcmp(reply, "Usage: /toggle <setting>"), "/toggle alone gave [%s]", reply);
    reply = zox_tst_setting_run(world, set_gone, "0.1");
    zox_tst_check(!strcmp(reply, "Setting unavailable") && zox_getv(gone, SettingFloat) == 0.5f, "/set on an unsupported setting gave [%s]", reply);
    zox_delete(manager);
}

// settings_reset: reset_settings (options' About Reset) sets each back to its value as spawned, marked to save, those
//  already there left unmarked
static void zox_tst_settings_reset_check(ecs* world) {
    const entity manager = zox_new();
    const entity fog = spawn_setting_float(world, manager, "Fog", 0.5f, (float2) { 0, 1 });
    const entity grass = spawn_setting_byte(world, manager, "Grass Animation", 1);
    const entity lod = spawn_setting_byte_slider(world, manager, "Lod", 2, (byte2) { 1, 4 });
    zox_setv(fog, SettingFloat, 0.25f);
    zox_setv(grass, SettingByte, 0);
    const int count = reset_settings(world, manager);
    zox_tst_check(count == 2, "reset changed [%i] settings, wants 2 (fog, grass)", count);
    // marked to save is the Refresh: Dirty is an event, dirty_cleanup_event removes it as it is added, so it is never
    //  seen here (the /set path's settings_args checks the same Refresh)
    zox_tst_check(zox_getv(fog, SettingFloat) == 0.5f && zox_has(fog, Refresh),
        "fog reset to [%f], wants 0.5 and marked to save", zox_getv(fog, SettingFloat));
    zox_tst_check(zox_getv(grass, SettingByte) == 1 && zox_has(grass, Refresh),
        "grass reset to [%i], wants 1 and marked to save", zox_getv(grass, SettingByte));
    zox_tst_check(zox_getv(lod, SettingByte) == 2 && !zox_has(lod, Refresh), "lod, at its default, is [%i], marked [%i]",
        zox_getv(lod, SettingByte), zox_has(lod, Refresh));
    zox_delete(manager);
}

void zox_tsts_settings_args() {
    zox_tst_add("settings_args", zox_tst_settings_ready, zox_tst_settings_args_check, 10);
    zox_tst_set_setup("settings_args", NULL, 1);
    zox_tst_add("settings_reset", zox_tst_settings_ready, zox_tst_settings_reset_check, 10);
    zox_tst_set_setup("settings_reset", NULL, 1);
}
