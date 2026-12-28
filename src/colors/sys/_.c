#include "colors.c"
#include "dyes.c"

// A realm's steps (realm_generate_start), each its own: an observer adds its work tag as the realm starts generating,
//  its system ends it (src/_/fun/generate.c) and waits on what it reads by its query excludes
//  - a system ends its step first, merged with its spawns: no early continue leaves the realm generating
void zox_systems_zoxel_colors(ecs* world) {
    zox_system_1(
        realm_colors_spawn_system,
        zoxp_spawn,
        [out] core.GenerateCounter,
        [in] core.Seed,
        [none] realms.Realm,
        [none] colorz.GenerateTheme
    );
    zox_on_add(realm_theme_generate_event, [out] core.GenerateCounter, [none] realms.Realm, [none] core.Generating);
    zox_system_1(
        realm_dyes_spawn_system,
        zoxp_spawn,
        [out] core.GenerateCounter,
        [in] core.Seed,
        [none] realms.Realm,
        [none] colorz.GenerateDyes,
        [none] !colorz.GenerateTheme
    );
    zox_on_add(realm_dyes_generate_event, [out] core.GenerateCounter, [none] realms.Realm, [none] core.Generating);
    zox_system_1(
        realm_style_system,
        zoxp_spawn,
        [out] core.GenerateCounter,
        [none] realms.Realm,
        [none] ui.GenerateStyle,
        [none] !colorz.GenerateTheme
    );
    zox_on_add(realm_style_generate_event, [out] core.GenerateCounter, [none] realms.Realm, [none] core.Generating);
}
