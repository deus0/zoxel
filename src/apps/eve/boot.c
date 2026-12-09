void zox_apps_boot(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        spawn_help_arg(world, e);
        saves_settings(world, e);
        sounds_settings(world, e);
        on_boot_game_store(world, e);
        zox_add(e, Booted);
    }
}
