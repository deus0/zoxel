// where a user aims to place a block: the cell before the block it hits (terrain, or a model: a bed), or grass it hits
//  (a model you walk through, replaced: aimed at the ground the aim catches grass as often as not); 0 if out of range
static inline byte item_place_aim(ecs* world, entity user, entity* chunk, byte3* local) {
    const RaycastVoxelData* ray = zox_get(user, RaycastVoxelData);
    if (ray->distance > zox_getv(user, RaycastRange) ||
        (ray->result != rayhit_terrain && ray->result != rayhit_block_vox)) {
        return 0;
    }
    const byte replace = ray->result == rayhit_block_vox && block_walk_through(world, ray->hit_block);
    *chunk = replace ? ray->chunk : ray->chunk_last;
    *local = replace ? ray->positionl : ray->positionl_last;
    return 1;
}

// NOTE: A block item used (Activate, its press): aimed at a block in range (item_place_aim) its user's place swing
//  starts, the block placed at the swing's hit (item_place, eve/place.c)
void item_activate_system(iter* it) {
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Activate);
    zox_sys_in(Quantity);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Activate, activate);
        zox_sys_i(Quantity, quantity);
        if (activate->value != zox_dirty_active ||
            !quantity->value)
        {
            continue;
        }
        entity block = zox_get_link(world, e, BlockLink);
        if (!zox_valid(block) ||
            !zox_has(block, BlockIndex))
        {
            zox_loge("invalid block [%s]",
                zox_getn(block));
            continue;
        }
        entity user = zox_get_parent(world, e);
        entity chunk;
        byte3 local;
        if (!item_place_aim(world, user, &chunk, &local)) {
            continue;
        }
        // the swing: the block goes in at its hit (item_place, eve/place.c), where they aim then
        skeleton_swing_begin(world, user, e, zox_current_time, zox_getv(e, SwingTime), zox_swing_place,
            zox_get(user, RaycastVoxelData)->hit);
    }
    zox_sys_on_end();
} zoxd_system(item_activate_system);

// NOTE: A block item's place, at its swing's hit: into the terrain where its user aims now (the cell before the hit)
void item_place(ecs* world, entity e, entity user) {
    if (!zox_valid(e) || !zox_valid(user) || !zox_getv(e, Quantity) || !zox_has(user, RaycastVoxelData)) {
        return;
    }
    const entity block = zox_get_link(world, e, BlockLink);
    if (!zox_valid(block) || !zox_has(block, BlockIndex)) {
        return;
    }
    entity chunk;
    byte3 positionl;
    if (!item_place_aim(world, user, &chunk, &positionl)) {
        return;
    }
    byte block_index = zox_getv(block, BlockIndex);
    if (!zox_valid(chunk) ||
        !zox_has(chunk, VoxelNodeQueue)
    ) {
        zox_loge("Invalid rayhit chunk on user [%s]",
            zox_getn(user));
        return;
    }
    // a bed or door fills its box, refused unless it's all air or grass (multi_block_place)
    const entity terrain = zox_get_parent(world, chunk);
    // turned to the way the placer faces
    const int3 size = zox_has(block, BlockSize) ? zox_getv(block, BlockSize) : (int3) { 1, 1, 1 };
    const float3 forward = block_placer_forward(world, user);
    const byte direction = block_direction_from_forward(forward, size);
    // a pointed block (a gravity cube) the way its placer looks, any of 6; a facing one (a chest) to its placer
    const byte data = block_place_data(world, block, forward);
    // the cell aimed at its near end, it sticks out away
    const int3 base = block_base_from_target(chunk_block_position(world, chunk, positionl), size, direction);
    if (!multi_block_place(world, terrain, zox_get_parent(world, terrain), base, block_index, direction, data)) {
        spawn_sound_effect(world, sound_effect_out_of_range, user);
        return;
    }
    zox_getm(e, Quantity)->value--;
    zox_add(e, QuantityDirty);
    zox_add(e, Dirty);
    zox_add(e, DataDirty);
    // place block sound
    spawn_sound_effect(world, sound_effect_place, user);
}
