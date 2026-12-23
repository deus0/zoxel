// its settings, spawned on the app (App Initialize)
void models_settings(ecs* world, entity e) {
    setting_tags(world, spawn_setting_byte_slider(world, e, "Block Res", block_depth, block_depth_limits), zox_id(SettingTabWorld), zox_id(SettingBlockRes));
    setting_tags(world, spawn_setting_byte(world, e, "Outlines", zox_block_outlines), zox_id(SettingTabVideo), zox_id(SettingOutlines));
#ifdef zox_dev
    setting_tags(world, spawn_setting_byte_slider(world, e, "Terrain Res", terrain_depth, terrain_depth_limits), zox_id(SettingTabWorld), zox_id(SettingTerrainRes));
#endif
}

// Block Res: blocks' depth, their prefabs' sizes to it (bodies follow, parts/fun/depth.c)
void block_depth_set(ecs* world, byte depth) {
    block_depth = depth;
    const int2 size = int2_single(powers_of_two[block_depth]);
    const int3 size3 = int3_single(powers_of_two[block_depth]);
    zox_set(prefab_texture, TextureSize, { size });
    zox_set(prefab_vox_texture, TextureSize, { size });
    zox_set(prefab_vox, NodeDepth, { block_depth });
    zox_set(prefab_vox, ChunkSize, { size3 });
    zox_set(prefab_vox_generated, NodeDepth, { block_depth });
    zox_set(prefab_vox_generated, ChunkSize, { size3 });
    zox_set(prefab_block_vox, NodeDepth, { block_depth });
    zox_set(prefab_block_vox, ChunkSize, { size3 });
}

// Outlines: every block's, its model's dark edges and its plain texture's border; a game sets its default (import_zoxgame)
void block_outlines_set(ecs* world, byte on) {
    zox_block_outlines = on;
    set_block_texture_outline(world, on);
}

// a setting changed (its Dirty, added again each frame it changes: a slider dragged)
void models_settings_on_dirty(iter* it) {
    byte dbg_log = 0;
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(ZoxName);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(ZoxName, name);
        if (zox_has(e, SettingByte)) {
            byte value = zox_getv(e, SettingByte);
            if (dbg_log) {
                zox_log("Byte Setting [%s] Set [%i]", name->value, value);
            }
            if (zox_has(e, SettingOutlines)) {
                block_outlines_set(world, value);
            } else if (zox_has(e, SettingBlockRes)) {
                block_depth_set(world, value);
            } else if (zox_has(e, SettingTerrainRes)) {
                terrain_depth = value;
            }
        }
    }
}

static void models_settings_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        models_settings(world, it->entities[i]);
    }
}

void models_settings_events(ecs* world) {
    zox_on_add(models_settings_event, [none] apps.App, [none] core.Initialize);
    zox_on_add(
        models_settings_on_dirty,
        [in] core.ZoxName,
        [none] settings.Setting,
        [none] core.Dirty,
    );
}
