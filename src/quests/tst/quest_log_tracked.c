#ifndef zox_module_universe
// tst: quest_log_tracked, opening the quest log, the tracked quest's icon shows it's tracked (its overlay on)
//  - gives a void character a quest and tracks it, as a quest giver does, opens the quest log
//  - its icon (DataLink the quest) has its overlay showing (it showed none tracked, only clicking set it)
//  - handed in, it's done: untracked (the tracker empty), its icon in Done shows no overlay, clicking it doesn't track it
//  - no terrain or generated realm quest: the icon's tracked state is the behavior under test
//  - run: bash bsh/tst.sh quest_log_tracked
byte zox_tst_qlt_stage = 0;
int zox_tst_qlt_frames = 0;
entity zox_tst_qlt_quest = 0;
int zox_tst_qlt_shown = -1;
int zox_tst_qlt_done_shown = -1;
byte zox_tst_qlt_todo_hidden = 0;
byte zox_tst_qlt_todo_empty = 0;
byte zox_tst_qlt_done_tracked = 1;  // the handed in quest still tracked, or its tracker's text left
byte zox_tst_qlt_click_tracked = 1; // clicking its icon in Done tracked it again
entity zox_tst_qlt_done_icon = 0;

// the handed in quest tracked: its character's link, or text on the tracker
static inline byte zox_tst_qlt_tracked(ecs* world, entity character) {
    const entity canvas = zox_get_link(world, dbg_player, CanvasLink);
    const entity tracker = zox_valid(canvas) ? zox_get_child_by_id(world, canvas, zox_id(QuestTracker)) : 0;
    char* text = zox_valid(tracker) ? get_zext_text(zox_get(tracker, TextData)) : NULL;
    const byte has_text = text && text[0];
    free(text);
    return zox_get_link(world, character, QuestTracked) == zox_tst_qlt_quest || has_text;
}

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
    // before its click (a tracked quest's click untracks it)
    if (zox_tst_qlt_stage == 3) {
        const entity overlay = zox_get_child_by_id(world, icon, zox_id(IconOverlay));
        zox_tst_qlt_done_shown = zox_valid(overlay) && !zox_getv(overlay, Invisible) && zox_getv(overlay, Alpha) > 0;
        const entity todo = zox_valid(todo_tab) ? zox_getv(todo_tab, Target) : 0;
        zox_tst_qlt_todo_hidden = zox_valid(todo) && zox_getv(todo, Invisible);
        zox_tst_qlt_todo_empty = zox_valid(todo) && !zox_tst_qlt_icon(world, todo, zox_tst_qlt_quest);
        zox_tst_qlt_done_tracked = zox_tst_qlt_tracked(world, character);
    }
    static byte captured;
    if (!captured) {
        captured = 1;
        zox_tst_ui_capture("quest_done.bmp");
        return 0;
    }
    if (zox_screenshot_request[0]) {
        return 0;
    }
    // clicked in Done, its click event runs as the tag is added
    if (zox_tst_qlt_stage == 3) {
        zox_tst_qlt_done_icon = icon;
        zox_add(icon, Click);
        zox_tst_qlt_stage = 4;
        return 0;
    }
    const entity overlay_now = zox_get_child_by_id(world, zox_tst_qlt_done_icon, zox_id(IconOverlay));
    zox_tst_qlt_click_tracked = zox_tst_qlt_tracked(world, character) ||
        (zox_valid(overlay_now) && !zox_getv(overlay_now, Invisible) && zox_getv(overlay_now, Alpha) > 0);
    return 1;
}

void zox_tst_quest_log_tracked_check(ecs* world) {
    const entity canvas = zox_get_link(world, dbg_player, CanvasLink);
    const entity log = zox_get_child_by_id(world, canvas, zox_id(MenuQuests));
    const entity icon = zox_valid(log) ? zox_tst_qlt_icon(world, log, zox_tst_qlt_quest) : 0;
    zox_tst_check(zox_tst_qlt_shown >= 0, "the quest log has no icon for the tracked quest");
    zox_tst_check(zox_tst_qlt_shown == 1, "the tracked quest's icon doesn't show it's tracked");
    zox_tst_check(zox_valid(icon) && zox_has(icon, PickupDisabled), "a quest icon can be picked up");
    zox_tst_check(zox_tst_qlt_done_shown == 0 && zox_tst_qlt_todo_hidden && zox_tst_qlt_todo_empty,
        "Done did not show the handed-in quest untracked, with ToDo empty and hidden");
    zox_tst_check(!zox_tst_qlt_done_tracked, "the handed-in quest is still tracked (or its tracker kept its text)");
    zox_tst_check(!zox_tst_qlt_click_tracked, "clicking the handed-in quest's icon tracked it");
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
