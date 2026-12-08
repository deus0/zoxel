entity spawn_prefab_keyboard(ecs *world, entity p) {
    zox_prefab_child(p);
    zox_prefab_name("keyboard");
    zox_add(e, Keyboard);
    for (byte i = zox_key_none + 1; i < zox_key_count; i++) {
        entity key = zox_prefab_variant(world, prefab_zevice_button);
        zox_set_parent(world, key, e);
        zox_setv(key, DeviceButtonType, i);
    }
    return e;
}

entity spawn_keyboard(ecs *world, entity p) {
    zox_instance(p);
    zox_name("keyboard");
    return e;
}
