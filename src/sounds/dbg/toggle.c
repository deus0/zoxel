void toggle_sound(ecs *world, int32_t keycode) {
    (void) world;
    if (keycode == 'm') {
        nosounds = !nosounds;
        zox_log("Sound %s", nosounds ? "Disabled" : "Enabled");
    }
}
