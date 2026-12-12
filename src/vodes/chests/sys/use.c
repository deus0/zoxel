// NOTE: Opens the chest a character uses (fun/open.c chest_use_open), on the main thread: its windows, its sounds
void chest_use_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        chest_use_open(world, e);
    }
    zox_sys_on_end();
} zoxd_system(chest_use_system);
