#include "families.c"
#include "realm.c"
#include "biome.c"

void zox_systems_zoxel_blocks(ecs* world) {
    zox_system_1(
        blocks_realm_spawn_system,
        zoxp_spawn,
        [out] core.GenerateCounter,
        [in] core.Seed,
        [none] realms.Realm,
        [none] blocks.GenerateBlocks,
        [none] !colorz.GenerateTheme
    );
    zox_on_add(realm_blocks_generate_event, [out] core.GenerateCounter, [none] realms.Realm, [none] core.Generating);
}
