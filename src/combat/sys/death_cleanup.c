// a dead body lies death_body_time after it died, then is removed (a stop gap until bodies are looted and saved)
#define death_body_time 120.0
void death_clean_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(DiedTime);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(DiedTime, time);
        if (zox_current_time - time->value >= death_body_time) {
            entity camera = zox_get_link(world, e, CameraLink);
            if (zox_valid(camera)) {
                zox_set_parent(world, camera, 0);
            }
            zox_delete(e);
        }
    }
    zox_sys_on_end();
} zoxd_system(death_clean_system);
