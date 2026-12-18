// a stat's values changed in place (its DataDirty, a whole number at most): its journal hears of it (saves)
void stat_saved_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity e = it->entities[i];
        if (zox_has(e, StatValue)) zox_modified(e, StatValue);
        if (zox_has(e, StatValueMax)) zox_modified(e, StatValueMax);
        if (zox_has(e, ExperienceValue)) zox_modified(e, ExperienceValue);
        if (zox_has(e, ExperienceMax)) zox_modified(e, ExperienceMax);
    }
}

void zox_events_stats(ecs* world) {
    zox_on_add(stat_saved_event, [none] stats.Stat, [none] slots.DataDirty);
    // attributes boost their linked stats
    zox_on_add(
        attribute_bonus_event,
        [none] stats.Stat,
        [none] stats.StatAttribute,
        [none] slots.DataDirty,
    );
}
