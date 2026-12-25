// the "See Through Portals" setting (Video): off, portals are only their colour and no view past one is drawn
static void app_initialize_portals_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity setting = spawn_setting_byte(world, it->entities[i], "See Through Portals", portal_see_through);
        setting_tags(world, setting, zox_id(SettingTabVideo), zox_id(SettingSeeThroughPortals));
        if (zox_xr_active) {
            zox_add(setting, SettingUnsupported);   // only their colour there
        }
    }
}

static void portals_settings_on_dirty(iter* it) {
    zox_sys_world();
    zox_sys_begin();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        if (zox_has(e, SettingByte) && zox_has(e, SettingSeeThroughPortals)) {
            portal_see_through = zox_getv(e, SettingByte);
        }
    }
}
