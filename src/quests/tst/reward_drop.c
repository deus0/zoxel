// tst: quest_reward_drop, a quest's reward with no room for it drops at the character's feet (fun/reward.c give_item)
//  - quest_collect's character, its 4 slots full of other items: handing in drops the hat and the 7 coins as pickups there,
//      its slots hold what they did
//  - another with a slot free: the hat goes in it, only the coins drop
//  - another full, one slot the quest's own cookies: handed in they leave it, the hat goes there
//  - run: bash bsh/tst.sh quest_reward_drop
static const float3 zox_tst_reward_at = { 3, 4, 5 };
static entity zox_tst_reward_characters[3], zox_tst_reward_quests[3], zox_tst_reward_fillers[4];

// how many of item lie dropped at the character's feet, all of its pickups' quantities
static int zox_tst_reward_dropped(ecs* world, entity item) {
    int count = 0;
    zox_each_begin(PickupTime);
        if (zox_get_link(world, e, ItemLink) == item &&
            float3_distance(zox_getv(e, Position3D), zox_tst_reward_at) < 0.01f)
        {
            count += zox_getv(e, Quantity);
        }
    zox_each_end();
    return count;
}

static byte zox_tst_quest_reward_drop_ready(ecs* world) {
    static int step;
    static entity hats[3], coins[3];
    zox_tst_progress(step);
    const int i = step / 4;     // each character in turn: its slots full, one free, one the quest's cookies
    const entity character = zox_tst_reward_characters[i];
    switch (step % 4) {
        case 0:
            zox_tst_collect_spawn(world);
            zox_tst_reward_characters[i] = zox_tst_collect_character;
            hats[i] = zox_tst_collect_hat;
            coins[i] = zox_tst_collect_coin;
            zox_setv(zox_tst_collect_character, Position3D, zox_tst_reward_at);
            break;
        case 1: {
            const entity realm = zox_get_link(world, character, RealmLink);
            const char* names[] = { "rock", "stick", "leaf", "bone" };
            for (int j = 0; j < 4 - !!i; j++) {
                zox_tst_reward_fillers[j] = zox_tst_collect_item(world, realm, names[j]);
                zox_tst_check(add_item_to_slot_manager(world, zox_tst_collect_inventory, character, zox_tst_reward_fillers[j], 1),
                    "the [%s] didn't go in the inventory", names[j]);
            }
            if (i == 2) {
                zox_tst_collect_pickup(world, 5);
            }
            zox_tst_reward_quests[i] = spawn_quest_doing(world, character, zox_tst_collect_quest);
            break;
        }
        case 2:
            zox_add(zox_tst_reward_quests[i], QuestDone);
            request_quest_handin(world, character, zox_tst_reward_quests[i]);
            request_quest_reward(world, character, zox_tst_reward_quests[i]);
            break;
        case 3: {
            zox_tst_waiting = "the quest handed in";
            if (!zox_has(zox_tst_reward_quests[i], QuestRewarded)) {
                return 0;
            }
            const int hats_dropped = zox_tst_reward_dropped(world, hats[i]);
            const int coins_dropped = zox_tst_reward_dropped(world, coins[i]);
            const int hats_held = count_user_items(world, character, hats[i]);
            const char* slots = i == 2 ? "a slot of its items" : i ? "one free slot" : "no free slot";
            zox_tst_check(hats_dropped == !i && hats_held == !!i, "%s: [%i] hats dropped and [%i] held", slots, hats_dropped, hats_held);
            zox_tst_check(coins_dropped == 7, "%s: [%i] coins dropped, not 7", slots, coins_dropped);
            for (int j = 0; j < 4 - !!i; j++) {
                zox_tst_check(count_user_items(world, character, zox_tst_reward_fillers[j]) == 1, "%s: item [%i] it held is gone", slots, j);
            }
            break;
        }
    }
    return ++step == 12;
}

void zox_tsts_quest_reward_drop(ecs* world) {
    zox_tst_add("quest_reward_drop", zox_tst_quest_reward_drop_ready, NULL, 10);
    zox_tst_set_setup("quest_reward_drop", NULL, 1);
}
