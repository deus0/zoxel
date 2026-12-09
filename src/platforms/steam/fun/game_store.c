#ifdef zox_include_steam
#include "../../../../bash/steam/steamwrapper.c"
#endif

byte steam_running(ecs* world) {
    zox_filter(query, steam.Steam, core.Ready);
    iter it = ecs_query_iter(world, query);
    const byte running = ecs_query_next(&it);
    ecs_query_fini(query);
    return running;
}

entity spawn_steam(ecs* world, entity app) {
    entity service = zox_new();
    zox_add(service, Steam);
    zox_link(world, service, AppLink, app);
#ifdef zox_include_steam
    if (initialize_steam()) {
        authenticate_user();
        zox_add(service, Ready);
        zox_log("> game store [steam]")
    } else {
        zox_loge("! steam failed to initialize")
    }
#endif
    return service;
}

void dispose_game_store(ecs* world) {
    (void) world;
#ifdef zox_include_steam
    if (steam_running(world)) {
        shutdown_steam();
    }
#endif
}

void unlock_achievement(ecs* world, const char* achievement) {
    (void) world;
#ifdef zox_include_steam
    if (steam_running(world)) {
        zox_logv(" > [steam] unlocking achievement [%s]", achievement)
        steam_unlock_achievement(achievement);
        return;
    }
#endif
    zox_logv(" > [none] unlocking achievement [%s]", achievement);
}
