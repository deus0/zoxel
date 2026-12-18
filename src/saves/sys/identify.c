// Gives SaveIdentify entities their persistent ID (an ID needs a writable world, spawners are deferred)
//  - immediate, at the save phase: the journals then record the new members the same frame
//  - collected first (no query): removing the tag moves them, any more wait for the next frame
void save_identify_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world2();
    entity identify[256];
    const int count = zox_each_collect(world, zox_id(SaveIdentify), identify, 256);
    for (int i = 0; i < count; i++) {
        const entity e = identify[i];
        if (!assign_entity_id(world, e)) {
            zox_loge("[save_identify_system] could not identify [%s]", zox_get_name(e));
        }
        zox_remove(e, SaveIdentify);
    }
    zox_sys_on_end();
} zoxd_system(save_identify_system);
