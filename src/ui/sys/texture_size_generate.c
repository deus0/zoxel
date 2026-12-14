// a layout's size changed: its texture drawn again, its new size
void texture_size_generate_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        texture_generate(world, e);
    }
    zox_sys_on_end();
} zoxd_system(texture_size_generate_system);
