#include "maps.c"
#include "maps_image.c"
#include "maps_plan.c"
#include "maps_legend.c"
#include "maps_regions.c"
#include "maps_slice.c"
#include "maps_view.c"
#include "maps_cost.c"
#include "maps_dump.c"
#include "portals_map.c"

static void process_launch_towns(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        char* argv[3];
        if (launch_argument(world, it->entities[i], zox_lookup(world, "towns"), argv)) {
            process_arguments_maps_dump(world, argv, 3);
            process_portals_map(world, argv);
        }
    }
}

void zox_systems_towns_debug(ecs* world) {
    zox_system(
        town_texture_system,
        zoxp_update,
        [out] textures.TextureData,
        [out] rendering.TextureSize,
        [none] tunks.TownTexture,
        [none] tunks.GenerateTunkTexture
    );
    // --maps: off until asked for (maps_dump.c)
    zox_system_1(
        maps_dump_system,
        zoxp_dbg_end,
        0
    );
    zox_set_enabled_id(zox_id(maps_dump_system), 0);
    static const char* launch_args[] = { "--maps", "--maps-chunks", "--maps-seed", "--maps-out", "--maps-full",
        "--maps-regions", "--maps-slice", "--maps-view", "--portals-map" };
    spawn_launch_args(world, zox_lookup(world, "towns"), launch_args, sizeof(launch_args) / sizeof(*launch_args));
    zox_on_add(process_launch_towns, [none] args.ArgInvoke);
}
