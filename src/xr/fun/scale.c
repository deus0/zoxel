// XR scale: a metre is a block (default_vox_scale units), fixed, the world its real size (doc/design/vr.md): the
//  eyes, their distance apart, walking in the room and the hands tracked in metres, never scaled by heights (a
//  human 1.4 to 1.9m, a character ~2 blocks); the player's height ("XR Height", measured from the floor) maps their
//  arm onto the body's (fun/hands.c), a calibration scene later (doc/todo/next.md)
float xr_player_height = 1.7f;      // metres, setting: "XR Height"
#define xr_player_height_range (float2) { 1.2f, 2.2f }
float xr_view_scale = 1;            // the eyes' tracked positions scaled by it (fun/eye_render.c), this frame's

#define xr_terrain_far 10           // a headset's far terrain (terrain_lod_far), chunks: perf_xr

// VR's detail: blocks and bodies at the finest depth (block_depth_limits.y, 6: the hands close to the eyes)
void xr_depth_defaults(ecs* world) {
    block_depth_set(world, block_depth_limits.y);
}

// the tracked onto the world: a metre a block
static inline float xr_body_scale(ecs* world, entity character) {
    (void) world;
    (void) character;
    return default_vox_scale;
}

// its settings, spawned on the app (App Initialize): a headset's build only (zox_xr), regular builds and the
//  simulator keep the defaults
//  - Inputs: "Stick Select", the right hand's stick selection (the rays' fallback, L3 R3 toggle it too)
void xr_settings(ecs* world, entity e) {
#ifdef zox_xr
    setting_tags(world, spawn_setting_float(world, e, "XR Height", xr_player_height, xr_player_height_range), zox_id(SettingTabGame), zox_id(SettingXRHeight));
    setting_tags(world, spawn_setting_byte(world, e, "Stick Select", xr_navigating), zox_id(SettingTabInputs), zox_id(SettingXRStickSelect));
#else
    (void) world;
    (void) e;
#endif
}

void xr_navigator_set(ecs* world, byte on);     // fun/controller.c

// a setting changed (its Dirty, added again each frame it changes: a slider dragged)
void xr_settings_on_dirty(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(ZoxName);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(ZoxName, name);
        if (zox_has(e, SettingFloat) && zox_has(e, SettingXRHeight)) {
            xr_player_height = zox_getv(e, SettingFloat);
        }
        if (zox_has(e, SettingByte) && zox_has(e, SettingXRStickSelect) && zox_getv(e, SettingByte) != xr_navigating) {
            xr_navigator_set(world, zox_getv(e, SettingByte));
        }
    }
}

static void xr_settings_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        xr_settings(world, it->entities[i]);
    }
}

void xr_settings_events(ecs* world) {
    zox_on_add(xr_settings_event, [none] apps.App, [none] core.Initialize);
    zox_on_add(
        xr_settings_on_dirty,
        [in] core.ZoxName,
        [none] settings.Setting,
        [none] core.Dirty,
    );
}

void zox_systems_xr_scale(ecs* world) {
    // its settings: spawned on the app, applied when one changes (needs prefab_app)
    xr_settings_events(world);
}
