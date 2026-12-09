void platforms_steam_boot(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        spawn_steam(world, e);
    }
}

void zox_steam_events(ecs* world) {
    zox_on_add(
        platforms_steam_boot,
        [none] apps.App,
        [none] core.PreInitialize,
    );
}
