zox_tag(GameLog);           // a player's log, its character's child: its lines its ordered children, oldest first
zox_tag(GameLogEntry);      // a line: its text (TextData), its time, its kind and what it's about (DataLink)
zox_tag(GameLogNew);        // a line not on screen yet (ui/sys/show.c)
zoxc_double(GameLogTime);   // when it was logged, on its realm's clock (a ClockTime would tick on)
// a line's kind, its element style's too (its text's colour)
zox_tag(GameLogCombat);
zox_tag(GameLogItem);
zox_tag(GameLogLevel);
zox_tag(GameLogQuest);

void zox_components_game_log(ecs* world) {
    zoxd_tag(GameLog);
    zoxd_tag(GameLogEntry);
    zoxd_nf_tag(GameLogNew);
    zoxd_double(GameLogTime);
    zoxd_tag(GameLogCombat);
    zoxd_tag(GameLogItem);
    zoxd_tag(GameLogLevel);
    zoxd_tag(GameLogQuest);
}
