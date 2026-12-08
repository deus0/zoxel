#ifndef zox_module_universe
// tst: quest_log_tracked, opening the quest log, the tracked quest's icon shows it's tracked (its overlay on)
//  - gives a void character a quest and tracks it, as a quest giver does, opens the quest log
//  - its icon (DataLink the quest) has its overlay showing (it showed none tracked, only clicking set it)
//  - no terrain or generated realm quest: the icon's tracked state is the behavior under test
//  - run: bash bsh/tst.sh quest_log_tracked
byte zox_tst_qlt_stage = 0;
int zox_tst_qlt_frames = 0;
entity zox_tst_qlt_quest = 0;
int zox_tst_qlt_shown = -1;

static inline entity zox_tst_qlt_icon(ecs* world, entity e, entity quest) {
    if (zox_has(e, QuestIcon) && zox_get_link(world, e, DataLink) == quest) {
        return e;
    }
    iter it = zox_children(world, e);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity icon = zox_tst_qlt_icon(world, it.entities[i], quest);
            if (zox_valid(icon)) {
                return icon;
            }
        }
    }
    return 0;
}

byte zox_tst_quest_log_tracked_ready(ecs* world) {
    if (!zox_tst_player_spawn_ready(world)) {
        return 0;
    }
    const entity character = zox_tst_player_character(world);
    zox_tst_qlt_frames++;
    zox_tst_progress(zox_tst_qlt_frames);
    zox_tst_waiting = "the quest log";
    if (zox_tst_qlt_stage == 0) {
        zox_tst_qlt_quest = spawn_quest_doing(world, character, prefab_quest);
        track_quest(world, character, zox_tst_qlt_quest);
        zox_tst_qlt_stage = 1;
        return 0;
    }
    if (zox_tst_qlt_stage == 1) {
        toggle_ui_with_id(world, spawn_player_menu_quests, zox_id(MenuQuests), dbg_player);
        zox_tst_qlt_stage = 2;
        return 0;
    }
    const entity canvas = zox_get_link(world, dbg_player, CanvasLink);
    const entity log = zox_get_child_by_id(world, canvas, zox_id(MenuQuests));
    const entity icon = zox_valid(log) ? zox_tst_qlt_icon(world, log, zox_tst_qlt_quest) : 0;
    if (!zox_valid(icon) || zox_has(icon, DataDirty) || zox_has(icon, DataUpdate)) {
        return 0;
    }
    const entity overlay = zox_get_child_by_id(world, icon, zox_id(IconOverlay));
    zox_tst_qlt_shown = zox_valid(overlay) && !zox_getv(overlay, Invisible);
    return 1;
}

void zox_tst_quest_log_tracked_check(ecs* world) {
    (void) world;
    zox_tst_check(zox_tst_qlt_shown >= 0, "the quest log has no icon for the tracked quest");
    zox_tst_check(zox_tst_qlt_shown == 1, "the tracked quest's icon doesn't show it's tracked");
}

void zox_tsts_quest_log_tracked(ecs* world) {
    zox_tst_add("quest_log_tracked", zox_tst_quest_log_tracked_ready, zox_tst_quest_log_tracked_check, 30);
    zox_tst_set_setup("quest_log_tracked", zox_tst_void_setup, 1);
}

#endif
