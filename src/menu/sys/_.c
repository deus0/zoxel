#include "blocks.c"
#include "halls.c"

// the menu's realm asks for its theme, bodies and these two, none of a game's realm's steps (it never adds core Generating)
void zox_systems_zoxel_menu(ecs* world) {
    zox_system_1(
        menu_blocks_spawn_system,
        zoxp_spawn,
        [out] core.GenerateCounter,
        [in] core.Seed,
        [none] zoxel_menu.MainMenuRealm,
        [none] zoxel_menu.GenerateMenuBlocks,
        [none] !colorz.GenerateTheme
    );
    zox_system_1(
        menu_halls_spawn_system,
        zoxp_spawn,
        [out] core.GenerateCounter,
        [none] zoxel_menu.MainMenuRealm,
        [none] zoxel_menu.GenerateMenuHalls,
        [none] !zoxel_menu.GenerateMenuBlocks,
        [none] !blocks.BlocksDirty,
        [none] !parts.GenerateBodies
    );
}
