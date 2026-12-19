// Gives SaveIdentify entities their persistent ID (an ID needs a writable world, spawners are deferred)
//  - immediate, at the save phase: the journals then record the new members the same frame
//  - collected first (no query), every one there is: removing the tag moves them
//  - one that fails keeps its tag, it's tried again next frame
void save_identify_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world2();
    entity_array_d* identify = zox_each_collect(world, zox_id(SaveIdentify));
    for (size_t i = 0; i < identify->size; i++) {
        const entity e = identify->data[i];
        if (assign_entity_id(world, e)) {
            zox_remove(e, SaveIdentify);
        }
    }
    dispose_entity_array_d(identify);
    zox_sys_on_end();
} zoxd_system(save_identify_system);
