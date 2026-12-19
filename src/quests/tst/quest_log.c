// the quest log's fixture: the ui fixture's canvas and its player (a canvas' quest log is its player's), given a bare
//  character in a realm with no quests, the player's quest tracker (spawn_quest_tracker) on the canvas; no game,
//  terrain or generated realm quest
static entity zox_tst_ql_player, zox_tst_ql_character;

static byte zox_tst_ql_fixture(ecs* world) {
    if (zox_tst_ql_player) {
        return 1;
    }
    const entity canvas = zox_tst_ui_fixture_canvas(world);
    if (!canvas) {
        return 0;
    }
    zox_tst_ql_player = zox_get_link(world, canvas, PlayerLink);
    const entity realm = zox_new();
    zox_tst_ql_character = zox_new();
    zox_set_link(world, zox_tst_ql_character, RealmLink, realm);
    zox_set_link(world, zox_tst_ql_character, PlayerLink, zox_tst_ql_player);
    zox_set_link(world, zox_tst_ql_player, CharacterLink, zox_tst_ql_character);
    spawn_quest_tracker(world, canvas, zox_tst_ql_player);
    nohud = 0;
    return 0;
}

static inline entity zox_tst_ql_log(ecs* world) {
    const entity canvas = zox_get_link(world, zox_tst_ql_player, CanvasLink);
    return zox_get_child_by_id(world, canvas, zox_id(MenuQuests));
}

static entity zox_tst_ql_tab(ecs* world, entity e, int index) {
    if (zox_has(e, TabButton) && zox_getv(e, ChildIndex) == index) {
        return e;
    }
    iter it = zox_children(world, e);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity tab = zox_tst_ql_tab(world, it.entities[i], index);
            if (zox_valid(tab)) {
                return tab;
            }
        }
    }
    return 0;
}

static inline entity zox_tst_ql_icon(ecs* world, entity e, entity quest) {
    if (zox_has(e, QuestIcon) && zox_get_link(world, e, DataLink) == quest) {
        return e;
    }
    iter it = zox_children(world, e);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity icon = zox_tst_ql_icon(world, it.entities[i], quest);
            if (zox_valid(icon)) {
                return icon;
            }
        }
    }
    return 0;
}

static inline byte zox_tst_ql_overlay_shown(ecs* world, entity icon) {
    const entity overlay = zox_valid(icon) ? zox_get_child_by_id(world, icon, zox_id(IconOverlay)) : 0;
    return zox_valid(overlay) && !zox_getv(overlay, Invisible) && zox_getv(overlay, Alpha) > 0;
}

// tst: quest_log_tracked, opening the quest log, the tracked quest's icon shows it's tracked (its overlay on)
//  - the fixture's character given a quest and tracking it, as a quest giver does, then the quest log opened
//  - its icon (DataLink the quest) has its overlay showing (it showed none tracked, only clicking set it)
//  - handed in, it's done: untracked (the tracker empty), its icon in Done shows no overlay, clicking it doesn't track it
//  - run: bash bsh/tst.sh quest_log_tracked
static byte zox_tst_qlt_stage;
static entity zox_tst_qlt_quest, zox_tst_qlt_done_icon;
static int zox_tst_qlt_shown = -1, zox_tst_qlt_done_shown = -1;
static byte zox_tst_qlt_todo_hidden, zox_tst_qlt_todo_empty;
static byte zox_tst_qlt_done_tracked = 1;  // the handed in quest still tracked, or its tracker's text left
static byte zox_tst_qlt_click_tracked = 1; // clicking its icon in Done tracked it again

// the handed in quest tracked: its character's link, or text on the tracker
static inline byte zox_tst_qlt_tracked(ecs* world) {
    const entity canvas = zox_get_link(world, zox_tst_ql_player, CanvasLink);
    const entity tracker = zox_get_child_by_id(world, canvas, zox_id(QuestTracker));
    char* text = zox_valid(tracker) ? get_zext_text(zox_get(tracker, TextData)) : NULL;
    const byte has_text = text && text[0];
    free(text);
    return zox_get_link(world, zox_tst_ql_character, QuestTracked) == zox_tst_qlt_quest || has_text;
}

static byte zox_tst_quest_log_tracked_ready(ecs* world) {
    zox_tst_progress(zox_tst_qlt_stage);
    zox_tst_waiting = "the quest log";
    if (!zox_tst_ql_fixture(world)) {
        return 0;
    }
    if (zox_tst_qlt_stage == 0) {
        zox_tst_qlt_quest = spawn_quest_doing(world, zox_tst_ql_character, prefab_quest);
        track_quest(world, zox_tst_ql_character, zox_tst_qlt_quest);
        zox_tst_qlt_stage = 1;
        return 0;
    }
    if (zox_tst_qlt_stage == 1) {
        spawn_player_menu_quests(world, zox_tst_ql_player);
        zox_tst_qlt_stage = 2;
        return 0;
    }
    const entity log = zox_tst_ql_log(world);
    if (zox_tst_qlt_stage == 2) {
        const entity icon = zox_valid(log) ? zox_tst_ql_icon(world, log, zox_tst_qlt_quest) : 0;
        if (!zox_valid(icon) || zox_has(icon, DataDirty) || zox_has(icon, DataUpdate)) {
            return 0;
        }
        zox_tst_qlt_shown = zox_tst_ql_overlay_shown(world, icon);
        if (!zox_tst_qlt_shown) {
            return 1;
        }
        const entity done = zox_tst_ql_tab(world, log, 1);
        zox_tst_check(zox_valid(done), "the quest log has no Done tab");
        if (!zox_valid(done)) {
            return 1;
        }
        zox_add(zox_tst_qlt_quest, QuestHandedin);
        zox_tst_click(world, zox_tst_ql_player, done);
        zox_tst_qlt_stage = 3;
        return 0;
    }
    zox_tst_waiting = "the handed in quest in Done";
    const entity todo_tab = zox_tst_ql_tab(world, log, 0);
    const entity done_tab = zox_tst_ql_tab(world, log, 1);
    const entity done = zox_valid(done_tab) ? zox_getv(done_tab, Target) : 0;
    const entity icon = zox_valid(done) ? zox_tst_ql_icon(world, done, zox_tst_qlt_quest) : 0;
    if (!zox_valid(icon) || zox_has(icon, DataDirty) || zox_has(icon, DataUpdate) || zox_getv(done, Invisible) ||
        !zox_getv(done_tab, ActiveState))
    {
        return 0;
    }
    // before its click (a tracked quest's click untracks it), then clicked in Done: its click event runs as the tag is added
    if (zox_tst_qlt_stage == 3) {
        zox_tst_qlt_done_shown = zox_tst_ql_overlay_shown(world, icon);
        const entity todo = zox_valid(todo_tab) ? zox_getv(todo_tab, Target) : 0;
        zox_tst_qlt_todo_hidden = zox_valid(todo) && zox_getv(todo, Invisible);
        zox_tst_qlt_todo_empty = zox_valid(todo) && !zox_tst_ql_icon(world, todo, zox_tst_qlt_quest);
        zox_tst_qlt_done_tracked = zox_tst_qlt_tracked(world);
        zox_tst_qlt_done_icon = icon;
        zox_add(icon, Click);
        zox_tst_qlt_stage = 4;
        return 0;
    }
    zox_tst_qlt_click_tracked = zox_tst_qlt_tracked(world) || zox_tst_ql_overlay_shown(world, zox_tst_qlt_done_icon);
    return 1;
}

static void zox_tst_quest_log_tracked_check(ecs* world) {
    const entity log = zox_tst_ql_log(world);
    const entity icon = zox_valid(log) ? zox_tst_ql_icon(world, log, zox_tst_qlt_quest) : 0;
    zox_tst_check(zox_tst_qlt_shown >= 0, "the quest log has no icon for the tracked quest");
    zox_tst_check(zox_tst_qlt_shown == 1, "the tracked quest's icon doesn't show it's tracked");
    zox_tst_check(zox_valid(icon) && zox_has(icon, PickupDisabled), "a quest icon can be picked up");
    zox_tst_check(zox_tst_qlt_done_shown == 0 && zox_tst_qlt_todo_hidden && zox_tst_qlt_todo_empty,
        "Done did not show the handed-in quest untracked, with ToDo empty and hidden");
    zox_tst_check(!zox_tst_qlt_done_tracked, "the handed-in quest is still tracked (or its tracker kept its text)");
    zox_tst_check(!zox_tst_qlt_click_tracked, "clicking the handed-in quest's icon tracked it");
    const entity overlay = zox_valid(icon) ? zox_get_child_by_id(world, icon, zox_id(IconOverlay)) : 0;
    track_quest(world, zox_tst_ql_character, 0);
    set_children_render_disabled(world, log, 0);
    zox_tst_check(zox_valid(overlay) && zox_getv(overlay, Alpha) == 0,
        "revealing the quest log showed the untracked quest overlay");
    zox_tst_ui_fixture_check(world);
}

// tst: quest_log_new, a quest given while the quest log's open shows in its ToDo (with the quest log open a new quest
//  didn't add)
//  - the fixture's character, the quest log opened with no quests, then a quest given and tracked as a quest giver does
//  - its icon appears in the open log's ToDo
//  - run: bash bsh/tst.sh quest_log_new
static byte zox_tst_qln_stage;
static entity zox_tst_qln_quest;

static byte zox_tst_quest_log_new_ready(ecs* world) {
    zox_tst_progress(zox_tst_qln_stage);
    zox_tst_waiting = "the new quest in the open quest log";
    if (!zox_tst_ql_fixture(world)) {
        return 0;
    }
    const entity log = zox_tst_ql_log(world);
    if (zox_tst_qln_stage == 0) {
        spawn_player_menu_quests(world, zox_tst_ql_player);
        zox_tst_qln_stage = 1;
        return 0;
    }
    if (zox_tst_qln_stage == 1) {
        if (!zox_valid(log)) {
            return 0;
        }
        zox_tst_qln_quest = spawn_quest_doing(world, zox_tst_ql_character, prefab_quest);
        track_quest(world, zox_tst_ql_character, zox_tst_qln_quest);
        zox_tst_qln_stage = 2;
        return 0;
    }
    return zox_valid(log) && zox_valid(zox_tst_ql_icon(world, log, zox_tst_qln_quest));
}

static void zox_tst_quest_log_new_check(ecs* world) {
    const entity log = zox_tst_ql_log(world);
    zox_tst_check(zox_valid(log), "the quest log didn't open");
    zox_tst_check(zox_valid(log) && zox_valid(zox_tst_ql_icon(world, log, zox_tst_qln_quest)),
        "the quest given while the log was open isn't in it");
    zox_tst_ui_fixture_check(world);
}

void zox_tsts_quest_log(ecs* world) {
    (void) world;
    zox_tst_add("quest_log_tracked", zox_tst_quest_log_tracked_ready, zox_tst_quest_log_tracked_check, 30);
    zox_tst_set_setup("quest_log_tracked", NULL, 1);
    zox_tst_ui_set_app("quest_log_tracked");
    zox_tst_add("quest_log_new", zox_tst_quest_log_new_ready, zox_tst_quest_log_new_check, 30);
    zox_tst_set_setup("quest_log_new", NULL, 1);
    zox_tst_ui_set_app("quest_log_new");
}
