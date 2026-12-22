// where a user aims to place a block: the cell before the solid ground it hits; 0 if out of range or aimed at a model
//  (a bed, grass: not solid ground, never placed on, doc/design/blocks.md; exceptions, pipes on pipes, later)
static inline byte item_place_aim(ecs* world, entity user, entity* chunk, byte3* local) {
    (void) world;
    const RaycastVoxelData* ray = zox_get(user, RaycastVoxelData);
    if (ray->distance > zox_getv(user, RaycastRange) || ray->result != rayhit_terrain) {
        return 0;
    }
    *chunk = ray->chunk_last;
    *local = ray->positionl_last;
    return 1;
}

// where a user's block item would go now: the aimed cell (item_place_aim) its near end, turned to where its user looks;
//  0 if it can't (none left, not aimed); the place (item_place) and its preview (placement_gizmo_system) share it
byte item_place_plan(ecs* world, entity item, entity user, BlockPlace* place) {
    entity block = zox_valid(item) ? zox_get_link(world, item, BlockLink) : 0;
    entity chunk;
    byte3 local;
    if (!zox_valid(block) || !zox_has(block, BlockIndex) || !zox_getv(item, Quantity) || !zox_valid(user) ||
        !zox_has(user, RaycastVoxelData) || !item_place_aim(world, user, &chunk, &local) || !zox_valid(chunk) ||
        !zox_has(chunk, VoxelNodeQueue)) {
        return 0;
    }
    float3 forward = block_placer_forward(world, user);
    // on a block's side: hung on it as its side block, its front out from it; it doesn't hang from a ceiling
    const entity side = zox_get_link(world, block, BlockSideLink);
    if (zox_valid(side)) {
        const float3 face = zox_get(user, RaycastVoxelData)->normal;
        if (face.y < 0) {
            return 0;
        } else if (!face.y) {
            block = side;
            forward = float3_scale(face, -1);
        }
    }
    place->terrain = zox_get_parent(world, chunk);
    place->realm = zox_get_parent(world, place->terrain);
    place->size = block_size_of(world, block);
    place->value = zox_getv(block, BlockIndex);
    place->direction = block_direction_from_forward(forward, place->size);
    // a pointed block (a gravity cube) the way its placer looks, any of 6; a facing one (a chest) to its placer
    place->data = block_place_data(world, block, forward);
    place->base = block_base_from_target(chunk_block_position(world, chunk, local), place->size, place->direction);
    return 1;
}

// would placing go in now: exactly where item_place places (its plan, and multi_block_place's rules)
byte item_place_fits(ecs* world, entity item, entity user, BlockPlace* place) {
    return item_place_plan(world, item, user, place) &&
        multi_block_fits(world, place->terrain, place->realm, place->base, place->value, place->direction);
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
        BlockPlace place;
        if (!item_place_plan(world, e, user, &place)) {
            continue;
        }
        // the swing: the block goes in at its hit (item_place, eve/place.c), where it was aimed now (what the preview
        //  showed): the ray at the hit can graze something else (a bed's edge) frame to frame
        zox_set(e, ItemPlaceAim, { place });
        skeleton_swing_begin(world, user, e, zox_current_time, zox_getv(e, SwingTime), zox_swing_place,
            zox_get(user, RaycastVoxelData)->hit);
    }
    zox_sys_on_end();
} zoxd_system(item_activate_system);

// NOTE: A block item's place, at its swing's hit: where it was aimed at the swing's start (ItemPlaceAim), else now; refused
//  unless it still fits there (multi_block_place) and some are left
void item_place(ecs* world, entity e, entity user) {
    BlockPlace place;
    if (zox_has(e, ItemPlaceAim)) {
        place = zox_getv(e, ItemPlaceAim);
        zox_remove(e, ItemPlaceAim);
        if (!zox_getv(e, Quantity)) {
            return;
        }
    } else if (!item_place_plan(world, e, user, &place)) {    // no swing (placed directly): where it's aimed now
        return;
    }
    if (!multi_block_place(world, place.terrain, place.realm, place.base, place.value, place.direction, place.data)) {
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
