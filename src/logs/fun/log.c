// a player's character's log: the one kept over a respawn (game_log_keep), else a new one
entity spawn_game_log(ecs* world, entity character, entity player) {
    entity e = zox_valid(player) ? zox_get_child_by_id(world, player, zox_id(GameLog)) : 0;
    if (!e) {
        e = zox_new();
        zox_set_unique_name(e, "game_log");
        zox_add(e, GameLog);
        zox_add_ordered_children(e);
        zox_setv(e, EventTime, 0);      // until its next line shows (ui/sys/show.c)
    }
    zox_set_parent_non_fragment(world, e, character);
    return e;
}

// a respawn's body goes: its log waits on its player for the next character
void game_log_keep(ecs* world, entity character, entity player) {
    const entity log = zox_get_child_by_id(world, character, zox_id(GameLog));
    if (log) {
        zox_set_parent_non_fragment(world, log, player);
    }
}

// adds a line to a character's log, 0 for one without (only a player's has one)
//  - kind: its tag's id (zox_id(GameLogCombat)..), subject: what it's about, or 0
//  - its text is written now, so it reads the same once its subject's gone
entity game_log_add(ecs* world, entity character, entity kind, const char* text, entity subject) {
    const entity log = zox_valid(character) ? zox_get_child_by_id(world, character, zox_id(GameLog)) : 0;
    if (!log) {
        return 0;
    }
    const entity e = zox_new();
    zox_set_parent(world, e, log);
    zox_add_id(e, kind);
    zox_setv(e, GameLogTime, clock_time_of(world, zox_get_link(world, character, RealmLink)));
    TextData data = { 0 };
    set_zext(&data, text);
    zox_set_ptr(e, TextData, data);
    dispose_TextData(&data);
    if (zox_valid(subject)) {
        zox_set_link(world, e, DataLink, subject);
    }
    zox_add(e, GameLogNew);
    zox_add(e, GameLogEntry);
    return e;
}

// a line of an entity's name in a format ("You killed %s")
entity game_log_add_name(ecs* world, entity character, entity kind, const char* format, entity subject) {
    char text[game_log_text_max], name[64];
    name_text(zox_valid(subject) && zox_has(subject, ZoxName) ? zox_getv(subject, ZoxName) : "something", name, sizeof(name));
    snprintf(text, sizeof(text), format, name);
    return game_log_add(world, character, kind, text, subject);
}
