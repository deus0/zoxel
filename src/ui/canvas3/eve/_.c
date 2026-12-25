// someone died: every 3D ui it holds fades out and goes (canvas3_follow, its children: its health bar, name label, marker), its body lies
//  there long after
#define ui_death_fade 0.6f      // seconds
void on_ui_owner_died(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        entity_array_d* uis = zox_children_collect(world, it->entities[i], zox_id(Canvas3));
        for (size_t j = 0; j < uis->size; j++) {
            const entity ui = uis->data[j];
            zox_setv(ui, Alpha, 1);
            zox_setv(ui, AnimationStart, zox_current_time);
            zox_setv(ui, FadeOutTime, ui_death_fade);
            zox_setv(ui, DestroyInTime, ui_death_fade);
        }
        dispose_entity_array_d(uis);
    }
}
