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

// a character died: its killer's log and its own say so, a player's
static void death_log_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        const entity e = it->entities[i];
        const entity attacker = zox_get_link(world, e, AttackerLink);
        game_log_add_name(world, attacker, zox_id(GameLogCombat), "You killed %s", e);
        game_log_add_name(world, e, zox_id(GameLogCombat), "%s killed you", attacker);
    }
}

void zox_events_stats(ecs* world) {
    zox_on_add(stat_saved_event, [none] stats.Stat, [none] slots.DataDirty);
    zox_on_add(death_log_event, [none] characters.Character, [none] core.DeathDirty);
    // attributes boost their linked stats
    zox_on_add(
        attribute_bonus_event,
        [none] stats.Stat,
        [none] stats.StatAttribute,
        [none] slots.DataDirty,
    );
}
