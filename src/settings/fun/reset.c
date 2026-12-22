// every setting under parent (the app's) back to its default (SettingDefault): its observers told (Dirty) and its save
//  (Refresh), those already there left alone. Returns how many changed
int reset_settings(ecs* world, entity parent) {
    int count = 0;
    // collected first: a setting's first Dirty makes a table, which ends an iteration over them
    entity_array_d* settings = zox_children_collect(world, parent, zox_id(SettingDefault));
    for (size_t i = 0; i < settings->size; i++) {
        const entity e = settings->data[i];
        const float value = zox_getv(e, SettingDefault);
        if (zox_has(e, SettingByte) && zox_getv(e, SettingByte) != (byte) value) {
            zox_setm(e, SettingByte, (byte) value);
        } else if (zox_has(e, SettingFloat) && zox_getv(e, SettingFloat) != value) {
            zox_setm(e, SettingFloat, value);
        } else {
            continue;
        }
        zox_add(e, Dirty);
        zox_add(e, Refresh);   // the save (setting_save_system on Update), once a frame
        count++;
    }
    dispose_entity_array_d(settings);
    return count;
}
