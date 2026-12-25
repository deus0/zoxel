#include "block_health.c"
#include "fire.c"

// we should just add dirty hook to the settings entities

void app_initialize_vodes(ecs* world, entity app) {
    setting_tags(world, spawn_setting_byte(world, app, "Vox Cracks", block_vox_cracks), zox_id(SettingTabVideo),
        zox_id(SettingVoxCracks));
#ifdef zox_debug_settings
    setting_tags(world, spawn_setting_byte(world, app, "No Vodes", zox_disable_vodes), zox_id(SettingTabDebug), zox_id(SettingNoVodes));
#endif
}

static void app_initialize_vodes_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        app_initialize_vodes(world, it->entities[i]);
    }
}

void zox_events_vodes3(ecs* world) {
    zox_on_add(app_initialize_vodes_event, [none] apps.App, [none] core.Initialize);
    zox_on_add(block_fire_spawned_event, [in] blocks.VoxelLocalPosition, [none] vodes3.BlockSpawned,
        (blocks.BlockLink, *), (chunks3.ChunkLink, *));
    zox_on_add(
        block_health_event,
        [in] stats.StatValue,
        [in] stats.StatValueMax,
        [none] stats.StatState,
        [none] core.Dirty,
    );
}
