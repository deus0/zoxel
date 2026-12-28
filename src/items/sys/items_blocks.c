// a thing of an ore's metal's key, "ore_<rank>_<thing>" (ore_2_coin; its block's item: ore_2): saved inventories
//  name it by it (saves), not by its name, which is generated (its name's a seed's: a new name list renamed it)
//  - its rank: the realm's ores in their order, one after another (blocks/ins/ore.c spawns them together)
static inline void ore_thing_key(ecs* world, entity ore, const char* thing, char* key, size_t size) {
    const entity realm = zox_get_parent(world, ore);
    int rank = 0;
    byte found = 0;
    iter it = zox_children(world, realm);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count && !found; i++) {
            found = it.entities[i] == ore;
            rank += !found && zox_has(it.entities[i], BlockOre);
        }
    }
    snprintf(key, size, thing ? "ore_%i_%s" : "ore_%i", rank, thing);
}

void items_realm_spawn_system(iter* it) {
    zox_sys_on_begin();
    byte dbg_log = 0;
    zox_sys_world();
    zox_sys_begin();
    zox_sys_out(GenerateCounter);
    zox_sys_in(BlockLinks);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_o(GenerateCounter, counter);
        zox_sys_i(BlockLinks, blocks);
        generate_step_end(world, e, zox_id(GenerateBlockItems), counter);
        if (!blocks->length) {
            zox_loge("No blocks to spawn items from")
            continue;
        }
        if (dbg_log) {
            zox_log("Spawning [%i] Block Items on Realm", blocks->length);
        }
        entity previous_soil_item = 0, previous_wood_item = 0;
        int turrets = 0;
        for (int j = 0; j < blocks->length; j++) {
            entity block = blocks->value[j];
            if (!zox_valid(block)) {
                zox_loge("Block Invalid at Realm [%i] - e [%lu] %s",
                    j,
                    block,
                    zox_get_name(block));
                continue;
            }
            // fillers (a bed's other half), flowing water and one held by a side (a hung sign, a leant torch) aren't items
            if (zox_has(block, BlockFiller) || zox_has(block, BlockWaterFlowing) || zox_has(block, BlockMounted)) {
                continue;
            }
            // a tree breaks into its wood, the last in the list
            if (zox_has(block, BlockTree)) {
                zox_link(world, block, ItemLink, previous_wood_item);
                continue;
            }
            entity item = spawn_block_item(
                world,
                e,
                block,
                dbg_log);
            if (zox_valid(item) && zox_has(block, BlockOre)) {
                char key[24];
                ore_thing_key(world, block, NULL, key, sizeof(key));
                zox_set_persistent_name(world, item, key);
            }
            // a metal's too, turret, turret_2..: a zoxball's way (zoxballs.c), one an ore in their order
            if (zox_valid(item) && zox_has(block, BlockTurret)) {
                char key[24];
                snprintf(key, sizeof(key), turrets ? "turret_%i" : "turret", turrets + 1);
                turrets++;
                zox_set_persistent_name(world, item, key);
            }
            // NOTE: If soil grass, just use last soil item in list (should be before it)
            entity drop_item = item;
            if (zox_has(block, BlockSoilGrass)) {
                drop_item = previous_soil_item;
            }
            // link to drop item
            zox_link(world, block, ItemLink, drop_item);
            const entity side = zox_get_link(world, block, BlockSideLink);
            if (zox_valid(side)) {
                zox_link(world, side, ItemLink, item);
            }
            if (zox_has(block, BlockWood)) {
                previous_wood_item = item;
            }
            if (zox_has(block, BlockSoil)) {
                previous_soil_item = item;
            }
        }
        zox_logv("Realm [items] spawned");
    }
    zox_sys_on_end();
} zoxd_system(items_realm_spawn_system);

// a realm starts generating (core Generating): its blocks' items are work to do
void realm_block_items_generate_event(iter* it) {
    generate_steps_begin(it, zox_id(GenerateBlockItems));
}
