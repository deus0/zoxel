// the realm's quests, each its own dialogue (gam/zoxel/story/sys/dialogues.c), given by some villagers
//  - slay: target slimes; collect (item set): hold target of the item, rewarded with the reward item
//  - xp and coins paid as it's handed in
//  - lines: greet, lead on, ask, given, still doing, done (and after handed in), reward, bye, declined
typedef struct {
    const char* name;
    byte target;
    const char* item;
    const char* reward;
    byte xp;
    byte coins;
    const char* lines[9];
} realm_quest_data;

const realm_quest_data realm_quests[] = {
    { "slem infestation", 6, 0, 0, 20, 6, { "Welcome traveler.", "I have a quest you may like.", "Slems ooze under my door!",
        "Squish six of them for me.", "You have already been commanded.", "You did well...", "I shall reward thee.",
        "Go on, giitt.", "Then begone." } },
    { "slem cull", 10, 0, 0, 30, 10, { "Ah, a strong arm.", "The slems eat my crops.", "Cull ten of them for me.",
        "The fields will thank you.", "The slems still feast.", "The fields are quiet again.",
        "Take this, for your trouble.", "Safe travels.", "The crops will wait, I suppose." } },
    { "slem scouting", 3, 0, 0, 10, 3, { "Psst, over here.", "Slems lurk past the gate.", "Thin them out, just three.",
        "Quietly now.", "Three, I said.", "Neatly done.", "A small token.", "Off you go.", "Pretend I said nothing." } },
    { "cookie collector", 5, "cookie", "top hat", 20, 5, { "Is that a cookie I smell?", "My Cookie Furnace Screams.",
        "I require cookies!", "I'll be waiting, hungrily.", "Five cookies, no fewer.", "Cookies! Glorious cookies!",
        "A hat, for your trouble.", "Crumbs be with you.", "More for me, then." } },
};

// the starting quest, find a town, what its elder says (the same places in the talk): one who comes without the quest is
//  asked too, and has found it as they say yes
static const char* const find_quest_lines[9] = { "Ah, a new face on our square.", "Few find the road to us.",
    "Will you call our town found?", "Then found it is.", "Come see me when you find us.", "You found us. I speak for this town.",
    "Cookies, for the long road.", "Our gate is open to you.", "The road is long. Rest a while." };

// a quest's pay: xp, and coins of the realm's coin item
static inline void realm_quest_pay(ecs* world, entity realm, entity quest, byte xp, byte coins) {
    zox_setv(quest, ExperienceValue, xp);
    const entity coin = realm_base_coin(world, realm);    // the realm's basest coin (coins.c)
    if (zox_valid(coin)) {
        zox_link(world, quest, QuestCoinLink, coin);
        zox_setv(quest, QuestCoins, coins);
    }
}

// a quest's reward: count of the realm's item named name
static inline void realm_quest_reward(ecs* world, entity realm, entity quest, const char* name, byte count) {
    const entity item = child_named(world, realm, zox_id(Item), name);
    if (zox_valid(item)) {
        zox_link(world, quest, QuestRewardLink, item);
        zox_setv(quest, QuestRewardCount, count);
    }
}

// a realm quest from its data: a slay quest of slime, or a collect quest of its item
static inline void spawn_realm_quest_data(ecs* world, entity realm, const realm_quest_data* data, entity slime) {
    const entity quest = spawn_realm_quest(world, prefab_quest, realm, data->name, "slay_slems");
    zox_setv(quest, QuestValue, 0);
    zox_setv(quest, QuestTarget, data->target);
    realm_quest_pay(world, realm, quest, data->xp, data->coins);
    if (data->item) {
        zox_add(quest, CollectQuest);
        const entity item = child_named(world, realm, zox_id(Item), data->item);
        zox_set_link(world, quest, ItemLink, item);
        zox_set_link(world, quest, TextureLink, zox_valid(item) ? zox_get_link(world, item, TextureLink) : 0);  // its icon
        realm_quest_reward(world, realm, quest, data->reward, 1);
    } else {
        zox_add(quest, SlayQuest);
        zox_link(world, quest, CharacterLink, slime);
    }
}

void quests_realm_spawn_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(GenerateCounter);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(GenerateCounter, counter);
        generate_step_end(world, e, zox_id(GenerateQuests), counter);
        // the starting quest: find a town, its elder gives 3 cookies for it (quests/eve/find.c)
        const entity find = spawn_realm_quest(world, prefab_quest, e, "find a town", "discord");
        zox_add(find, FindQuest);
        zox_link(world, e, StartingQuestLink, find);
        realm_quest_reward(world, e, find, "cookie", 3);
        realm_quest_pay(world, e, find, 10, 5);
        entity slime = 0;
        zox_each_link(world, e, CharacterLinks, character) {
            if (zox_has(character, CharacterSlime)) {
                slime = character;
                break;
            }
        }
        if (!slime) {
            zox_logw("no slime character to spawn realm quests with");
            continue;
        }
        for (int j = 0; j < (int) (sizeof(realm_quests) / sizeof(realm_quests[0])); j++) {
            spawn_realm_quest_data(world, e, &realm_quests[j], slime);
        }
        zox_logv("Realm [quests] [X] spawned.");
    }
    zox_sys_on_end();
} zoxd_system(quests_realm_spawn_system);

// a realm starts generating (core Generating): its quests are work to do
void realm_quests_generate_event(iter* it) {
    generate_steps_begin(it, zox_id(GenerateQuests));
}
