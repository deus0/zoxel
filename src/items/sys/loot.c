// the realm's loot groups (items/loot, doc/design/rewards.md): what's found in its chests, its dungeons' the same, and what
//  its smashable blocks hold

// a group giving one of the realm's things, each as likely; filled by what's added with an equal share
static entity spawn_loot_one(ecs* world, entity realm, const char* name) {
    const entity e = spawn_loot_group(world, realm, name);
    zox_add(e, LootOne);
    return e;
}

// food and potions, blocks, hats, and now and then a turret, one of its blocks' items as they are
static entity spawn_chest_loot(ecs* world, entity realm) {
    const entity food = spawn_loot_one(world, realm, "food loot"), blocks = spawn_loot_one(world, realm, "block loot");
    const entity hats = spawn_loot_one(world, realm, "hat loot"), turrets = spawn_loot_one(world, realm, "turret loot");
    zox_each_child(world, realm, zox_id(Item), item) {
        if (zox_has(item, ItemConsumable)) {
            spawn_loot(world, food, item, 1, 4);
        } else if (zox_has(item, Hat)) {
            spawn_loot(world, hats, item, 1, 1);
        } else if (zox_has(item, ItemBlock)) {
            const byte turret = zox_has(zox_get_link(world, item, BlockLink), BlockTurret);
            spawn_loot(world, turret ? turrets : blocks, item, 1, turret ? 1 : 4);
        }
    }
    const entity e = spawn_loot_group(world, realm, "chest loot");
    spawn_loot_of(world, e, food, 100);
    spawn_loot_of(world, e, blocks, 100);
    spawn_loot_of(world, e, food, 60);
    spawn_loot_of(world, e, blocks, 40);
    spawn_loot_of(world, e, hats, 25);
    spawn_loot_of(world, e, turrets, 10);
    return e;
}

// a coin or a few of its basest
static entity spawn_smash_loot(ecs* world, entity realm) {
    const entity e = spawn_loot_group(world, realm, "smash loot"), coin = realm_base_coin(world, realm);
    if (coin) {
        spawn_loot(world, e, coin, 100, 1);
        spawn_loot(world, e, coin, 50, 1);
        spawn_loot(world, e, coin, 25, 1);
    }
    return e;
}

// made once its items are (blocks', food, coins, hats), linked to its blocks
void loot_realm_spawn_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(GenerateCounter);
    zox_sys_in(BlockLinks);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(GenerateCounter, counter);
        zox_sys_i(BlockLinks, blocks);
        generate_step_end(world, e, zox_id(GenerateLoot), counter);
        if (zox_get_child_by_id(world, e, zox_id(DungeonLoot))) {
            continue;   // generated again: it keeps its groups, as its blocks
        }
        const entity chest = spawn_chest_loot(world, e), smash = spawn_smash_loot(world, e);
        zox_add(chest, DungeonLoot);
        for (int j = 0; j < blocks->length; j++) {
            const entity block = blocks->value[j];
            const entity group = zox_has(block, BlockChest) ? chest : zox_has(block, BlockSmash) ? smash : 0;
            if (group) {
                zox_set_link(world, block, LootLink, group);
            }
        }
    }
    zox_sys_on_end();
} zoxd_system(loot_realm_spawn_system);

// a realm starts generating (core Generating): its loot groups are work to do
void realm_loot_generate_event(iter* it) {
    generate_steps_begin(it, zox_id(GenerateLoot));
}
