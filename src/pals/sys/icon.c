// a pal's icon drawn: the pal's from then, and whatever shows it (its bar's slot, the window) shows it anew
void pal_icon_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(TextureData);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(TextureData, pixels);
        const entity pal = zox_get_link(world, e, PalIconOf);
        if (!pixels->length || !zox_valid(pal) || zox_get_link(world, pal, TextureLink) == e) {
            continue;
        }
        zox_set_link(world, pal, TextureLink, e);
        entity_array_d* shown = zox_linked_collect(world, DataLink, pal);
        for (size_t j = 0; j < shown->size; j++) {
            zox_add(shown->data[j], DataDirty);
        }
        dispose_entity_array_d(shown);
    }
    zox_sys_on_end();
} zoxd_system(pal_icon_system);

// one slot of a bar a pal: put in another, it leaves the one it was in
void pal_slot_once_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        const entity pal = zox_get_link(world, e, DataLink), bar = zox_get_parent(world, e);
        if (!zox_valid(pal) || !zox_has(pal, PalOrder) || !zox_valid(bar) || !zox_has(bar, Actionbar)) {
            continue;
        }
        entity_array_d* slots = zox_children_collect(world, bar, zox_id(Slot));
        for (size_t j = 0; j < slots->size; j++) {
            if (slots->data[j] != e && zox_get_link(world, slots->data[j], DataLink) == pal) {
                zox_set_link(world, slots->data[j], DataLink, 0);
                zox_add(slots->data[j], DataUpdate);
            }
        }
        dispose_entity_array_d(slots);
    }
    zox_sys_on_end();
} zoxd_system(pal_slot_once_system);
