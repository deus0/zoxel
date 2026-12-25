// its health gone, a pal faints (stats Faints: it doesn't die), and goes back in its ball to rest a while
void on_pal_fainted(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        if (!zox_has(e, PalSummoned)) {
            continue;
        }
        char words[96], name[64];
        snprintf(words, sizeof(words), "%s fainted", pal_name(world, e, name, sizeof(name)));
        zoxball_words(world, words, zoxball_burst_color, zox_getv(e, Position3D));
        const entity character = pal_owner_character(world, zox_get_link(world, e, PalOwner));
        if (character) {
            game_log_add_name(world, character, zox_id(GameLogCombat), "%s fainted, it's resting in its ball", e);
        }
        zox_setv(e, PalRestUntil, zox_current_time + pal_faint_rest);
        pal_dismiss(world, e);
    }
}
