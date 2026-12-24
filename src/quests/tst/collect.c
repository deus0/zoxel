// tst: quest_collect, a collect quest counts its item from the character's inventory as it changes
//  - bare: a realm with a cookie, a hat and a coin (stackable items), a collect quest (5 cookies, a hat reward), a character
//      with an inventory (slots) and a player's canvas with a quest tracker
//  - holding 1 cookie it's given the quest: it counts 1; picking 1 up (a stack grows): 2, the tracker says [2/5]
//  - picking 3 up: 5, done, the giver's marker turns to the yellow hand in ?
//  - eating 1 (its quantity drops): 4, not done, the marker gray again; picking 2 up: done
//  - handing it in takes 5 of the 6 cookies and gives the hat, its 20 xp (the soul's) and 7 coins
// tst: quest_slay, a slay quest counts its kills: only its target's, done at its target, the tracker says so
// tst: quest_choice, a quest dialogue's Accept and Decline choices
//  - Decline: its reply, no quest; talking again offers it again; Accept: the quest given, its reply
//  - handed in with no reward yet (a talk ended between the two): the next talk rewards it
static entity zox_tst_collect_character, zox_tst_collect_quest, zox_tst_collect_user_quest;
static entity zox_tst_collect_cookie, zox_tst_collect_hat, zox_tst_collect_coin, zox_tst_collect_inventory, zox_tst_collect_tracker;

// a realm item prefab, stackable, named name
static entity zox_tst_collect_item(ecs* world, entity realm, const char* name) {
    const entity e = zox_ins_named(world, prefab_item_stackable);
    zox_make_prefab(e);
    set_ZoxName(world, e, name);
    zox_set_parent(world, e, realm);
    return e;
}

// a character with an inventory of 4 slots, its player's canvas with a quest tracker
static entity zox_tst_collect_spawn_character(ecs* world, entity realm) {
    const entity canvas = zox_new();
    zox_tst_collect_tracker = zox_new();
    zox_add(zox_tst_collect_tracker, QuestTracker);
    zox_set(zox_tst_collect_tracker, TextData, { 0 });
    zox_set_parent(world, zox_tst_collect_tracker, canvas);
    const entity player = zox_new();
    zox_set_link(world, player, CanvasLink, canvas);
    const entity character = zox_new();
    zox_set_link(world, character, PlayerLink, player);
    zox_set_link(world, character, RealmLink, realm);
    zox_setv(character, Bounds3D, float3_single(0.5f));
    // a soul (its experience)
    const entity soul = zox_new();
    zox_add(soul, Stat);
    zox_add(soul, StatSoul);
    zox_setv(soul, ExperienceValue, 0);
    zox_set_parent_non_fragment(world, soul, character);
    zox_tst_collect_inventory = zox_new();
    zox_add(zox_tst_collect_inventory, Inventory);
    zox_set_parent(world, zox_tst_collect_inventory, character);
    for (int i = 0; i < 4; i++) {
        spawn_slot(world, zox_tst_collect_inventory, i);
    }
    return character;
}

static void zox_tst_collect_spawn(ecs* world) {
    const entity realm = zox_new();
    zox_tst_collect_cookie = zox_tst_collect_item(world, realm, "cookies");
    zox_tst_collect_hat = zox_tst_collect_item(world, realm, "hat");
    zox_tst_collect_coin = zox_tst_collect_item(world, realm, "coin");
    zox_tst_collect_quest = zox_tst_quest_realm_quest(world, realm, "cookie collector");
    zox_add(zox_tst_collect_quest, CollectQuest);
    zox_setv(zox_tst_collect_quest, QuestValue, 0);
    zox_setv(zox_tst_collect_quest, QuestTarget, 5);
    zox_link(world, zox_tst_collect_quest, ItemLink, zox_tst_collect_cookie);
    zox_link(world, zox_tst_collect_quest, QuestRewardLink, zox_tst_collect_hat);
    zox_setv(zox_tst_collect_quest, QuestRewardCount, 1);
    zox_setv(zox_tst_collect_quest, ExperienceValue, 20);
    zox_link(world, zox_tst_collect_quest, QuestCoinLink, zox_tst_collect_coin);
    zox_setv(zox_tst_collect_quest, QuestCoins, 7);
    zox_tst_collect_character = zox_tst_collect_spawn_character(world, realm);
}

static inline void zox_tst_collect_pickup(ecs* world, byte count) {
    zox_tst_check(add_item_to_slot_manager(world, zox_tst_collect_inventory, zox_tst_collect_character, zox_tst_collect_cookie, count),
        "[%i] cookies didn't go in the inventory", count);
}

// the quest counts value, done or not, its marker and tracker say so
static void zox_tst_collect_counts(ecs* world, byte value) {
    const entity quest = zox_tst_collect_user_quest;
    const byte done = value >= 5;
    zox_tst_check(zox_getv(quest, QuestValue) == value, "the quest counts [%i] cookies, not [%i]", zox_getv(quest, QuestValue), value);
    zox_tst_check(zox_has(quest, QuestDone) == done, "holding [%i] of 5 cookies the quest is%s done", value, done ? " not" : "");
    zox_tst_check(!strcmp(get_quest_marker_text(world, quest), done ? quest_marker_done : quest_marker_doing) &&
        color_equal(get_quest_marker_fill(world, quest), done ? quest_marker_fill : quest_marker_doing_fill),
        "holding [%i] cookies the marker isn't the %s ?", value, done ? "yellow" : "gray");
    char expected[32];
    snprintf(expected, sizeof(expected), "Collect [Cookies] [%i/5]", value);
    char* shown = get_zext_text(zox_get(zox_tst_collect_tracker, TextData));
    zox_tst_check(shown && strstr(shown, expected), "the tracker shows [%s], not [%s]", shown ? shown : "", expected);
    free(shown);
}

static byte zox_tst_quest_collect_ready(ecs* world) {
    static int step;
    zox_tst_progress(step);
    const entity character = zox_tst_collect_character;
    switch (step) {
        case 0:
            zox_tst_collect_spawn(world);
            break;
        case 1:
            zox_tst_collect_pickup(world, 1);
            break;
        case 2:
            zox_tst_collect_user_quest = spawn_quest_doing(world, character, zox_tst_collect_quest);
            track_quest(world, character, zox_tst_collect_user_quest);
            break;
        case 3:
            zox_tst_collect_counts(world, 1);
            zox_tst_collect_pickup(world, 1);
            break;
        case 4:
            zox_tst_collect_counts(world, 2);
            zox_tst_collect_pickup(world, 3);
            break;
        case 5: {
            zox_tst_collect_counts(world, 5);
            // one eaten (consume.c): its stack one less
            iter it = zox_children(world, character);
            while (zox_children_next(it)) {
                for (int i = 0; i < it.count; i++) {
                    if (zox_get_prefab(world, it.entities[i]) == zox_tst_collect_cookie) {
                        zox_getm(it.entities[i], Quantity)->value--;
                        zox_add(it.entities[i], QuantityDirty);
                    }
                }
            }
            break;
        }
        case 6:
            zox_tst_collect_counts(world, 4);
            zox_tst_collect_pickup(world, 2);
            break;
        case 7:
            zox_tst_collect_counts(world, 5);
            {
                zox_defer_begin();
                request_quest_handin(world, character, zox_tst_collect_user_quest);
                request_quest_handin(world, character, zox_tst_collect_user_quest);
                request_quest_reward(world, character, zox_tst_collect_user_quest);
                request_quest_reward(world, character, zox_tst_collect_user_quest);
                zox_defer_end();
            }
            break;
        default:
            if (!zox_has(zox_tst_collect_user_quest, QuestRewarded)) {
                return 0;
            }
            zox_tst_check(!request_quest_handin(world, character, zox_tst_collect_user_quest),
                "an already handed-in quest accepted a second hand-in");
            zox_tst_check(!request_quest_reward(world, character, zox_tst_collect_user_quest), "a rewarded quest was rewarded again");
            return 1;
    }
    step++;
    return 0;
}

static void zox_tst_quest_collect_check(ecs* world) {
    const entity character = zox_tst_collect_character;
    zox_tst_check(zox_has(zox_tst_collect_user_quest, QuestHandedin), "the quest wasn't handed in");
    zox_tst_check(count_user_items(world, character, zox_tst_collect_cookie) == 1,
        "handing in left [%i] of 6 cookies, not 1", count_user_items(world, character, zox_tst_collect_cookie));
    zox_tst_check(count_user_items(world, character, zox_tst_collect_hat) == 1, "handing in didn't give the hat");
    const float xp = zox_getv(zox_get_child_by_id(world, character, zox_id(StatSoul)), ExperienceValue);
    const uint coins = count_user_items(world, character, zox_tst_collect_coin);
    zox_tst_check(xp == 20, "handing in gave [%.0f] xp, not 20", xp);
    zox_tst_check(coins == 7, "handing in gave [%i] coins, not 7", coins);
}

static entity zox_tst_slay_quest, zox_tst_slay_slime;

static byte zox_tst_quest_slay_ready(ecs* world) {
    static int step;
    zox_tst_progress(step);
    if (step == 0) {
        const entity realm = zox_new();
        zox_tst_slay_slime = zox_new();
        const entity quest = zox_tst_quest_realm_quest(world, realm, "slem scouting");
        zox_add(quest, SlayQuest);
        zox_setv(quest, QuestValue, 0);
        zox_setv(quest, QuestTarget, 3);
        zox_link(world, quest, CharacterLink, zox_tst_slay_slime);
        zox_tst_collect_character = zox_tst_collect_spawn_character(world, realm);
        zox_tst_slay_quest = spawn_quest_doing(world, zox_tst_collect_character, quest);
        track_quest(world, zox_tst_collect_character, zox_tst_slay_quest);
    } else if (step == 1) {
        check_quest_slay(world, zox_tst_slay_quest, zox_new(), 0);    // not its target
        for (int i = 0; i < 4; i++) {
            check_quest_slay(world, zox_tst_slay_quest, zox_tst_slay_slime, 0);
        }
    } else {
        return 1;
    }
    step++;
    return 0;
}

static void zox_tst_quest_slay_check(ecs* world) {
    const entity quest = zox_tst_slay_quest;
    zox_tst_check(zox_getv(quest, QuestValue) == 3, "slaying 4 slimes and another counted [%i], not 3", zox_getv(quest, QuestValue));
    zox_tst_check(zox_has(quest, QuestDone), "the slay quest isn't done");
    char* shown = get_zext_text(zox_get(zox_tst_collect_tracker, TextData));
    zox_tst_check(shown && strstr(shown, "[3/3]"), "the tracker shows [%s], not [3/3]", shown ? shown : "");
    free(shown);
}

static const char* zox_tst_choice_lines[9] = { "hi", "a quest", "want it?", "thanks", "doing", "done", "reward", "bye",
    "pity" };
static entity zox_tst_choice_process, zox_tst_choice_pressed, zox_tst_choice_npc;
static byte zox_tst_choice_declined, zox_tst_choice_reoffered;

// talks on (next pressed at each speech line) until a line says until, returns 1 there
static byte zox_tst_choice_talk(ecs* world, const char* until) {
    const entity node = zox_get_link(world, zox_tst_choice_process, CurrentNodeLink);
    if (!node || !zox_has(node, SpeechNode)) {
        return 0;
    }
    if (!strcmp(zox_getv(node, DialogueText), until)) {
        return 1;
    }
    if (node != zox_tst_choice_pressed) {
        zox_tst_choice_pressed = node;
        delayed_node_end(world, zox_tst_choice_process);
    }
    return 0;
}

// the asking line's option labelled label
static entity zox_tst_choice_option(ecs* world, const char* label) {
    const entity ask = zox_get_link(world, zox_tst_choice_process, CurrentNodeLink);
    for (int i = 0; ; i++) {
        const entity option = zox_get_link_index(world, ask, NodeLink, i);
        if (!option || (zox_has(option, DialogueOptionNode) && !strcmp(zox_getv(option, ZoxName), label))) {
            return option;
        }
    }
}

static void zox_tst_choice_begin(ecs* world) {
    zox_tst_choice_process = spawn_process_dialogue(world, prefab_process_dialogue,
        zox_get_link(world, zox_tst_choice_npc, Dialogue), zox_tst_collect_character, zox_tst_choice_npc);
    zox_tst_choice_pressed = 0;
}

static byte zox_tst_quest_choice_ready(ecs* world) {
    static int step;
    zox_tst_progress(step);
    switch (step) {
        case 0: {
            if (!zox_valid(prefab_node)) {
                return 0;
            }
            const entity realm = zox_new();
            zox_tst_collect_quest = zox_tst_quest_realm_quest(world, realm, "Choosy");
            zox_tst_collect_character = zox_tst_collect_spawn_character(world, realm);
            zox_tst_choice_npc = zox_new();
            zox_link(world, zox_tst_choice_npc, Dialogue, spawn_quest_dialogue(world, realm, zox_tst_collect_quest, zox_tst_choice_lines));
            zox_tst_choice_begin(world);
            break;
        }
        case 1:
        case 4:
            zox_tst_waiting = "the quest offered";
            if (!zox_tst_choice_talk(world, "want it?")) {
                return 0;
            }
            zox_tst_choice_reoffered += step == 4;
            dialogue_choose(world, zox_tst_choice_process, zox_tst_choice_option(world, step == 1 ? "Decline" : "Accept"));
            break;
        case 2:
            zox_tst_waiting = "the decline reply";
            if (!zox_tst_choice_talk(world, "pity")) {
                return 0;
            }
            zox_tst_choice_declined = !get_user_quest(world, zox_tst_collect_character, zox_tst_collect_quest);
            delayed_node_end(world, zox_tst_choice_process);
            break;
        case 3:
            zox_tst_waiting = "the declined talk to end";
            if (zox_valid(zox_tst_choice_process)) {
                return 0;
            }
            zox_tst_choice_begin(world);
            break;
        case 5: {
            zox_tst_waiting = "the accept reply";
            if (!zox_tst_choice_talk(world, "thanks")) {
                return 0;
            }
            // handed in, the talk gone before its reward
            const entity quest = get_user_quest(world, zox_tst_collect_character, zox_tst_collect_quest);
            zox_add(quest, QuestDone);
            zox_add(quest, QuestHandedin);
            delayed_node_end(world, zox_tst_choice_process);
            break;
        }
        case 6:
            zox_tst_waiting = "the accepted talk to end";
            if (zox_valid(zox_tst_choice_process)) {
                return 0;
            }
            zox_tst_choice_begin(world);
            break;
        case 7:
            zox_tst_waiting = "the handed in reply";
            return zox_tst_choice_talk(world, "done");
    }
    step++;
    return 0;
}

static void zox_tst_quest_choice_check(ecs* world) {
    zox_tst_check(zox_tst_choice_declined, "declining gave the quest");
    zox_tst_check(zox_tst_choice_reoffered, "talking again after declining didn't offer the quest again");
    zox_tst_check(zox_valid(get_user_quest(world, zox_tst_collect_character, zox_tst_collect_quest)), "accepting didn't give the quest");
    zox_tst_check(zox_has(get_user_quest(world, zox_tst_collect_character, zox_tst_collect_quest), QuestRewarded),
        "a quest handed in and not rewarded wasn't by the next talk");
}

void zox_tsts_quest_collect(ecs* world) {
    zox_tst_add("quest_collect", zox_tst_quest_collect_ready, zox_tst_quest_collect_check, 10);
    zox_tst_set_setup("quest_collect", NULL, 1);
    zox_tst_add("quest_slay", zox_tst_quest_slay_ready, zox_tst_quest_slay_check, 10);
    zox_tst_set_setup("quest_slay", NULL, 1);
    zox_tst_add("quest_choice", zox_tst_quest_choice_ready, zox_tst_quest_choice_check, 10);
    zox_tst_set_setup("quest_choice", NULL, 1);
}
