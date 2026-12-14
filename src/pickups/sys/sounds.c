void pickup_sound_system(iter* it) {
    zox_sys_on_begin();
    if (nosounds) {
        return;
    }
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(PickedUp);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(PickedUp, pickedUp);
        if (pickedUp->value != zox_dirty_active) {
            continue;
        }
        // a coin clinks, by its metal (its ByteValue)
        const entity item = zox_get_link(world, e, ItemLink);
        if (zox_valid(item) && zox_has(item, Coin)) {
            spawn_coin_clink(world, zox_getv(item, ByteValue), e);
        } else {
            set_sound_source(world, spawn_sound_from_file_name(world, prefab_sound, "pickup2", 0, get_volume_sfx()), e);
        }
    }
    zox_sys_on_end();
} zoxd_system(pickup_sound_system);
