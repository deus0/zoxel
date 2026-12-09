static entity zox_tst_steam_app;

byte zox_tst_steam_boot_ready(ecs* world) {
    if (!zox_tst_steam_app) {
        zox_tst_steam_app = zox_new();
        zox_add(zox_tst_steam_app, App);
        zox_add(zox_tst_steam_app, PreInitialize);
        zox_tst_waiting = "the app's steam observer";
        return 0;
    }
    return zox_has(zox_tst_steam_app, Initialize);
}

void zox_tst_steam_boot_check(ecs* world) {
    entity app = zox_tst_steam_app;
    entity service = 0;
    int count = 0;
    zox_filter(query, steam.Steam);
    iter it = ecs_query_iter(world, query);
    while (ecs_query_next(&it)) {
        for (int i = 0; i < it.count; i++) {
            entity candidate = it.entities[i];
            if (zox_get_link(world, candidate, AppLink) == app) {
                service = candidate;
                count++;
            }
        }
    }
    ecs_query_fini(query);
    zox_tst_check(count == 1, "one steam service spawned, got [%i]", count);
    zox_tst_check(zox_get_link(world, service, AppLink) == app, "steam service links to its app");
#ifndef zox_include_steam
    zox_tst_check(!zox_has(service, Ready), "steam is not ready without the integration");
    zox_tst_check(!steam_running(world), "the running query agrees with the entity state");
#endif
    zox_delete(service);
    zox_delete(app);
    zox_tst_steam_app = 0;
}

void zox_tsts_steam(void) {
    zox_tst_add("steam_boot", zox_tst_steam_boot_ready, zox_tst_steam_boot_check, 10);
}
