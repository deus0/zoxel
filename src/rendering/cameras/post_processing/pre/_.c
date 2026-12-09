void spawn_prefabs_post_processing(ecs* world) {
    if (!zox_disable_post_processing) {
        add_prefab_post_processing(world, prefab_camera3);
        add_prefab_post_processing(world, prefab_camera_game);
    }
    zox_events_post_processing(world);  // prefab_app is there by then
}
