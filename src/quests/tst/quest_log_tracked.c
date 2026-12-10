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
int zox_tst_qlt_done_shown = -1;
byte zox_tst_qlt_todo_hidden = 0;
byte zox_tst_qlt_todo_empty = 0;

static entity zox_tst_qlt_tab(ecs* world, entity e, int index) {
    if (zox_has(e, TabButton) && zox_getv(e, ChildIndex) == index) {
        return e;
    }
    iter it = zox_children(world, e);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity tab = zox_tst_qlt_tab(world, it.entities[i], index);
            if (zox_valid(tab)) {
                return tab;
            }
        }
    }
    return 0;
}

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
        nohud = 0;
        toggle_ui_with_id(world, spawn_player_menu_quests, zox_id(MenuQuests), dbg_player);
        zox_tst_qlt_stage = 2;
        return 0;
    }
    const entity canvas = zox_get_link(world, dbg_player, CanvasLink);
    const entity log = zox_get_child_by_id(world, canvas, zox_id(MenuQuests));
    if (zox_tst_qlt_stage == 2) {
        const entity icon = zox_valid(log) ? zox_tst_qlt_icon(world, log, zox_tst_qlt_quest) : 0;
        if (!zox_valid(icon) || zox_has(icon, DataDirty) || zox_has(icon, DataUpdate)) {
            return 0;
        }
        const entity overlay = zox_get_child_by_id(world, icon, zox_id(IconOverlay));
        zox_tst_qlt_shown = zox_valid(overlay) && !zox_getv(overlay, Invisible) && zox_getv(overlay, Alpha) > 0;
        if (!zox_tst_qlt_shown) {
            return 1;
        }
        const entity done = zox_tst_qlt_tab(world, log, 1);
        zox_tst_check(zox_valid(done), "the quest log has no Done tab");
        if (!zox_valid(done)) {
            return 1;
        }
        zox_add(zox_tst_qlt_quest, QuestHandedin);
        zox_tst_click(world, dbg_player, done);
        zox_tst_qlt_stage = 3;
        return 0;
    }
    const entity todo_tab = zox_tst_qlt_tab(world, log, 0);
    const entity done_tab = zox_tst_qlt_tab(world, log, 1);
    const entity done = zox_valid(done_tab) ? zox_getv(done_tab, Target) : 0;
    const entity icon = zox_valid(done) ? zox_tst_qlt_icon(world, done, zox_tst_qlt_quest) : 0;
    if (!zox_valid(icon) || zox_has(icon, DataDirty) || zox_has(icon, DataUpdate) || zox_getv(done, Invisible) ||
        !zox_getv(done_tab, ActiveState))
    {
        return 0;
    }
    const entity overlay = zox_get_child_by_id(world, icon, zox_id(IconOverlay));
    zox_tst_qlt_done_shown = zox_valid(overlay) && !zox_getv(overlay, Invisible) && zox_getv(overlay, Alpha) > 0;
    const entity todo = zox_valid(todo_tab) ? zox_getv(todo_tab, Target) : 0;
    zox_tst_qlt_todo_hidden = zox_valid(todo) && zox_getv(todo, Invisible);
    zox_tst_qlt_todo_empty = zox_valid(todo) && !zox_tst_qlt_icon(world, todo, zox_tst_qlt_quest);
    static byte captured;
    if (!captured) {
        captured = 1;
        zox_tst_ui_capture("quest_done.bmp");
        return 0;
    }
    return !zox_screenshot_request[0];
}

void zox_tst_quest_log_tracked_check(ecs* world) {
    const entity canvas = zox_get_link(world, dbg_player, CanvasLink);
    const entity log = zox_get_child_by_id(world, canvas, zox_id(MenuQuests));
    const entity icon = zox_valid(log) ? zox_tst_qlt_icon(world, log, zox_tst_qlt_quest) : 0;
    zox_tst_check(zox_tst_qlt_shown >= 0, "the quest log has no icon for the tracked quest");
    zox_tst_check(zox_tst_qlt_shown == 1, "the tracked quest's icon doesn't show it's tracked");
    zox_tst_check(zox_valid(icon) && zox_has(icon, PickupDisabled), "a quest icon can be picked up");
    zox_tst_check(zox_tst_qlt_done_shown == 1 && zox_tst_qlt_todo_hidden && zox_tst_qlt_todo_empty,
        "Done did not show the handed-in tracked quest with ToDo empty and hidden");
    const entity character = zox_get_link(world, dbg_player, CharacterLink);
    const entity overlay = zox_valid(icon) ? zox_get_child_by_id(world, icon, zox_id(IconOverlay)) : 0;
    track_quest(world, character, 0);
    set_children_render_disabled(world, log, 0);
    zox_tst_check(zox_valid(overlay) && zox_getv(overlay, Alpha) == 0,
        "revealing the quest log showed the untracked quest overlay");
}

void zox_tsts_quest_log_tracked(ecs* world) {
    zox_tst_add("quest_log_tracked", zox_tst_quest_log_tracked_ready, zox_tst_quest_log_tracked_check, 30);
    zox_tst_set_setup("quest_log_tracked", zox_tst_void_setup, 1);
}

#endif
