#ifdef zox_debug
void zoxel_key_down_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        if (zox_getv(e, DeviceButtonType) == zox_key_f) {
            toggle_flymode(world, zox_key_f);
        }
    }
}
#endif
