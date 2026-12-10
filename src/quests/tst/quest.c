// tst: quest_tracking, the newest quest a character gets is tracked
//  - bare: a realm with 2 quests (as spawn_realm_quest makes them, prefabs, named), a character, its player and canvas
//      with a quest tracker (text)
//  - gives the character each realm quest the way a give quest dialogue node does (spawn_quest_doing, track_quest)
//  - after each: the character tracks it, it links the tracker, the tracker shows its text, it's named like its realm
//      quest, the older quest is unlinked from the tracker (its progress stops changing the tracker's text)
//  - untracking clears the tracker
static entity zox_tst_quest_character, zox_tst_quest_tracker, zox_tst_quest_realm_quests[2];

// the tracker shows quest's tracker text
static inline byte zox_tst_quest_tracker_shows(ecs* world, entity tracker, entity quest) {
    char* expected = get_quest_tracker_text(world, quest);
    const TextData* text_data = zox_get(tracker, TextData);
    const byte shows = expected && is_zext((TextData*) text_data, expected);
    free(expected);
    return shows;
}

static entity zox_tst_quest_realm_quest(ecs* world, entity realm, const char* name) {
    const entity e = zox_ins_named(world, prefab_quest);
    zox_make_prefab(e);
    set_ZoxName(world, e, name);
    zox_set_parent(world, e, realm);
    return e;
}

static void zox_tst_quest_given_check(ecs* world, entity quest, int index) {
    const entity character = zox_tst_quest_character, tracker = zox_tst_quest_tracker;
    zox_tst_check(zox_get_link(world, character, QuestTracked) == quest, "quest [%i] isn't tracked after getting it", index + 1);
    zox_tst_check(zox_get_link(world, quest, QuestTrackerLink) == tracker, "quest [%i] isn't linked to the tracker", index + 1);
    zox_tst_check(zox_tst_quest_tracker_shows(world, tracker, quest), "the tracker doesn't show quest [%i]", index + 1);
    // named like the realm quest it's from (it showed ?null?, as if the wrong quest)
    const char* name = zox_has(quest, ZoxName) ? zox_getv(quest, ZoxName) : "";
    const char* from_name = zox_getv(zox_tst_quest_realm_quests[index], ZoxName);
    zox_tst_check(zox_getp(world, quest) == zox_tst_quest_realm_quests[index] && !strcmp(name, from_name),
        "quest [%i] is named [%s], not [%s] like its realm quest", index + 1, name, from_name);
}

static byte zox_tst_quest_tracking_ready(ecs* world) {
    const entity realm = zox_new();
    zox_tst_quest_realm_quests[0] = zox_tst_quest_realm_quest(world, realm, "slay rats");
    zox_tst_quest_realm_quests[1] = zox_tst_quest_realm_quest(world, realm, "find a key");
    const entity canvas = zox_new();
    zox_tst_quest_tracker = zox_new();
    zox_add(zox_tst_quest_tracker, QuestTracker);
    zox_set(zox_tst_quest_tracker, TextData, { 0 });
    zox_set_parent(world, zox_tst_quest_tracker, canvas);
    const entity player = zox_new();
    zox_set_link(world, player, CanvasLink, canvas);
    zox_tst_quest_character = zox_new();
    zox_set_link(world, zox_tst_quest_character, PlayerLink, player);
    zox_set_link(world, zox_tst_quest_character, RealmLink, realm);
    return 1;
}

static void zox_tst_quest_tracking_check(ecs* world) {
    const entity character = zox_tst_quest_character;
    entity given[2];
    for (int i = 0; i < 2; i++) {
        given[i] = spawn_quest_doing(world, character, zox_tst_quest_realm_quests[i]);
        track_quest(world, character, given[i]);
        zox_tst_quest_given_check(world, given[i], i);
    }
    zox_tst_check(!zox_get_link(world, given[0], QuestTrackerLink), "the first quest is still linked to the tracker");
    track_quest(world, character, 0);
    zox_tst_check(!zox_get_link(world, character, QuestTracked), "untracking left a quest tracked");
    zox_tst_check(zox_get(zox_tst_quest_tracker, TextData)->length == 0, "untracking didn't clear the tracker");
}

void zox_tsts_quest(ecs* world) {
    zox_tst_add("quest_tracking", zox_tst_quest_tracking_ready, zox_tst_quest_tracking_check, 10);
    zox_tst_set_setup("quest_tracking", NULL, 1);
}
