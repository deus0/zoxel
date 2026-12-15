// tst: quest_log_new, a quest given while the quest log's open shows in its ToDo (current.md: with the quest log open
//  a new quest didn't add)
//  - a void character, the quest log opened with no quests, then a quest given and tracked as a quest giver does
//  - its icon appears in the open log's ToDo
//  - run: bash bsh/tst.sh quest_log_new
byte zox_tst_qln_stage = 0;
int zox_tst_qln_frames = 0;
entity zox_tst_qln_quest = 0;

byte zox_tst_quest_log_new_ready(ecs* world) {
    if (!zox_tst_player_spawn_ready(world)) {
        return 0;
    }
    const entity character = zox_tst_player_character(world);
    zox_tst_qln_frames++;
    zox_tst_progress(zox_tst_qln_frames);
    zox_tst_waiting = "the new quest in the open quest log";
    const entity canvas = zox_get_link(world, dbg_player, CanvasLink);
    const entity log = zox_get_child_by_id(world, canvas, zox_id(MenuQuests));
    if (zox_tst_qln_stage == 0) {
        nohud = 0;
        toggle_ui_with_id(world, spawn_player_menu_quests, zox_id(MenuQuests), dbg_player);
        zox_tst_qln_stage = 1;
        return 0;
    }
    if (zox_tst_qln_stage == 1) {
        if (!zox_valid(log)) {
            return 0;
        }
        zox_tst_qln_quest = spawn_quest_doing(world, character, prefab_quest);
        track_quest(world, character, zox_tst_qln_quest);
        zox_tst_qln_stage = 2;
        return 0;
    }
    return zox_valid(log) && zox_valid(zox_tst_qlt_icon(world, log, zox_tst_qln_quest));
}

void zox_tst_quest_log_new_check(ecs* world) {
    const entity canvas = zox_get_link(world, dbg_player, CanvasLink);
    const entity log = zox_get_child_by_id(world, canvas, zox_id(MenuQuests));
    zox_tst_check(zox_valid(log), "the quest log didn't open");
    zox_tst_check(zox_valid(log) && zox_valid(zox_tst_qlt_icon(world, log, zox_tst_qln_quest)),
        "the quest given while the log was open isn't in it");
}

void zox_tsts_quest_log_new(ecs* world) {
    zox_tst_add("quest_log_new", zox_tst_quest_log_new_ready, zox_tst_quest_log_new_check, 30);
    zox_tst_set_setup("quest_log_new", zox_tst_void_setup, 1);
}
