void spawn_weather(ecs* world, entity app) {
    if (!zox_is_players) {
        return;
    }
    if (!zox_valid(app)) {
        zox_loge("[spawn_weather] Invalid [app]");
        return;
    }
    const entity game = zox_get_child_by_id(world, app, zox_id(Game));
    const entity camera = main_cameras[0];
    if (!zox_valid(game) || !zox_valid(camera)) {
        zox_loge("[spawn_weather] Invalid game or camera");
        return;
    }
    const entity skybox = spawn_skybox(world, camera, shader_skybox);
    zox_link(world, game, Skybox, skybox);
    zox_logv("SPAWNED SKYBOX");
}

void weather_screen_ready_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        spawn_weather(world, it->entities[i]);
    }
}
