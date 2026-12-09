void block_spawned_reset_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_remove(e, BlockSpawned);
    }
    zox_sys_on_end();
} zoxd_system(block_spawned_reset_system);
