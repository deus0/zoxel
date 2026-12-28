#include "items_blocks.c"
#include "coins.c"
#include "potions.c"
#include "zoxballs.c"
#include "food.c"
#include "loot.c"

void zox_systems_zoxel_items(ecs* world) {
    // BlocksDirty: its blocks made but not all in BlockLinks yet (blocks/sys/indexes.c)
    zox_system_1(
        items_realm_spawn_system,
        zoxp_spawn,
        [out] core.GenerateCounter,
        [in] blocks.BlockLinks,
        [none] realms.Realm,
        [none] items.GenerateBlockItems,
        [none] !blocks.GenerateBlocks,
        [none] !biomes.GenerateBiomes,
        [none] !blocks.BlocksDirty
    );
    zox_on_add(realm_block_items_generate_event, [out] core.GenerateCounter, [none] realms.Realm, [none] core.Generating);
    zox_system_1(
        food_generate_system,
        zoxp_spawn,
        [in] core.Seed,
        [out] core.GenerateCounter,
        [none] realms.Realm,
        [none] consumables.GenerateConsumables,
        [none] !stats.GenerateStats,
        [none] !blocks.GenerateBlocks
    );
    zox_on_add(realm_consumables_generate_event, [out] core.GenerateCounter, [none] realms.Realm, [none] core.Generating);
    zox_system_1(
        loot_realm_spawn_system,
        zoxp_spawn,
        [out] core.GenerateCounter,
        [in] blocks.BlockLinks,
        [none] realms.Realm,
        [none] loot.GenerateLoot,
        [none] !items.GenerateBlockItems,
        [none] !consumables.GenerateConsumables,
        [none] !parts.GenerateGear
    );
    zox_on_add(realm_loot_generate_event, [out] core.GenerateCounter, [none] realms.Realm, [none] core.Generating);
}
