// on InsideBlockDirty, the frame it's added (walking block to block re-adds it: on Update it fired once)
void terrain_callback_inside_block(iter* it) {
    double spawn_rate = 0.2;
    zox_sys_world();
    zox_sys_begin();
    // cache voxels and colliders for speed
    const BlockLinks* blocks = get_first_terrain_voxels(it);
    if (!blocks) {
        zox_loge("terrain_callback_inside_block: No BlockLinks");
        return;
    }
    entity sounds[blocks->length];
    get_block_sounds(world, blocks, sounds);
    zox_sys_in(InsideBlock);
    zox_sys_in(Position3D);
    zox_sys_out(InsideBlockTime);
    for (int i = 0; i < it->count; i++) {
        zox_sys_i(InsideBlock, inside);
        zox_sys_i(Position3D, position);
        zox_sys_o(InsideBlockTime, time);
        // No sound for air
        if (!inside->value) {
            continue;
        }
        if (zox_current_time - time->value <= spawn_rate) {
            continue;
        }
        // Use block inside data to spawn sound
        // TODO: Block Inside Sounds (for grass)
        entity sound = sounds[inside->value - 1];
        if (!sound) {
            continue;
        }
        // TODO: Link properly to block
        spawn_sound_from_file_name(world, prefab_sound, "hit_grass", 0, 1);
        // position, in the block's own colours (its model's palette, or the fallback green)
        const entity block = blocks->value[inside->value - 1];
        const entity model = zox_valid(block) ? get_model_vox(world, zox_get_link(world, block, ModelLink)) : 0;    // a group of variants: its first
        const particle3_burst burst = {
            .position = position->value,
            .velocity = float3_zero,
            .spread = { 0.3f, 0.2f, 0.3f },
            .gravity = { 0, -6, 0 },
            .life = 0.3f,
            .fallback = { 0, 220, 150, 105 },
            .count = 3 };
        spawn_particle3_burst(world, model, &burst, (uint) (zox_current_time * 1000));
        time->value = zox_current_time;
    }
}

void inside_block_cleanup_event(iter* it) {
    zox_sys_world();
    for (int i = 0; i < it->count; i++) {
        zox_remove(it->entities[i], InsideBlockDirty);
    }
}
