// tst: game_log, lines added to a character's log (game_log_add): bare entities, no ui
//  - each has its text, its kind's tag alone, its realm's time and its subject, which can go without it
//  - past game_log_max the oldest go, the rest in order; a character without a log adds none
//  - a respawn's character has the last one's log (game_log_keep)
//  - run: bash bsh/tst.sh game_log
static byte zox_tst_gl_is(ecs* world, entity entry, const char* expected) {
    char* text = zox_valid(entry) ? get_zext_text(zox_get(entry, TextData)) : NULL;
    const byte same = text && !strcmp(text, expected);
    free(text);
    return same;
}

static byte zox_tst_game_log_ready(ecs* world) {
    const entity realm = zox_new(), player = zox_new(), character = zox_new(), slime = zox_new();
    zox_setv(realm, ClockTime, 90);
    zox_set_link(world, character, RealmLink, realm);
    set_ZoxName(world, slime, "slime");
    zox_tst_check(!game_log_add(world, slime, zox_id(GameLogCombat), "none", 0), "a character without a log logged");
    const entity log = spawn_game_log(world, character, player);
    const entity hit = game_log_add_name(world, character, zox_id(GameLogCombat), "You hit %s for 4", slime);
    zox_tst_check(zox_tst_gl_is(world, hit, "You hit Slime for 4"), "the line's text is wrong");
    zox_tst_check(zox_has(hit, GameLogCombat) && !zox_has(hit, GameLogItem) && !zox_has(hit, GameLogLevel) &&
        !zox_has(hit, GameLogQuest), "the line isn't tagged as its kind alone");
    zox_tst_check(zox_getv(hit, GameLogTime) == 90, "the line's time is [%f], not its realm's 90", zox_getv(hit, GameLogTime));
    zox_tst_check(zox_get_link(world, hit, DataLink) == slime, "the line isn't linked to the slime");
    zox_delete(slime);
    zox_tst_check(!zox_get_link(world, hit, DataLink) && zox_tst_gl_is(world, hit, "You hit Slime for 4"),
        "the line changed with its subject gone");
    // the cap, all in one merge
    zox_defer_begin();
    char text[16];
    for (int i = 0; i < game_log_max + 4; i++) {
        snprintf(text, sizeof(text), "line %i", i);
        game_log_add(world, character, zox_id(GameLogItem), text, 0);
    }
    zox_defer_end();
    const ordered_children entries = zox_get_ordered_children(world, log);
    zox_tst_check(entries.length == game_log_max, "the log keeps [%i] lines, not [%i]", entries.length, game_log_max);
    for (int i = 0; i < entries.length; i++) {
        snprintf(text, sizeof(text), "line %i", i + 4);
        zox_tst_check(zox_tst_gl_is(world, entries.value[i], text), "line [%i] isn't [%s]", i, text);
    }
    // a respawn
    const entity next = zox_new();
    game_log_keep(world, character, player);
    zox_delete(character);
    zox_tst_check(spawn_game_log(world, next, player) == log && zox_get_parent(world, log) == next,
        "the respawned character has another log");
    return 1;
}
