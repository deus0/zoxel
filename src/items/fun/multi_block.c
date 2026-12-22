// blocks bigger than one (beds, doors, BlockSize): the base voxel holds the block, the rest of its box holds the
//  realm's shared filler block (solid, draws nothing, BlockFiller), doc/plans/multi_block_vox.md
//  - placing one turns it to the placer's facing: its box turned about its base, its base's block data its direction,
//    each filler's its offset back to its base (chunks3/fun/block_data.c); refused unless its box is all air (grass
//    isn't replaced) and solid ground is under each of its bottom cells
//  - removing any part removes the rest (multi_block_removed): a filler its base, a base its fillers, the base drops it;
//    so does removing the ground under one, or under grass and flowers (block_needs_ground)
//  - main thread only: they write other chunks' queues

// a voxel's world block position from its chunk
static inline int3 chunk_block_position(ecs* world, entity chunk, byte3 local) {
    const int length = octree_size(zox_getv(chunk, NodeDepth));
    const int3 c = zox_getv(chunk, ChunkPosition);
    return (int3) { c.x * length + local.x, c.y * length + local.y, c.z * length + local.z };
}

static inline byte terrain_queue_voxel_from(ecs* world, entity terrain, int3 block, byte value, byte data,
    byte origin)
{
    byte3 local;
    const entity chunk = terrain_chunk_local(world, terrain, block, &local);
    if (!chunk) {
        return 0;
    }
    VoxelNodeQueue* queue = zox_getm(chunk, VoxelNodeQueue);
    a_VoxelNodeQueue(queue, (VoxelNodeUpdate) { .value = value, .data = data, .position = local, .origin = origin });
    return 1;
}

// the game's (a multi block's other parts as one goes): every machine makes these itself
static inline byte terrain_queue_voxel(ecs* world, entity terrain, int3 block, byte value, byte data) {
    return terrain_queue_voxel_from(world, terrain, block, value, data, zox_voxel_origin_game);
}

// a voxel's block data, 0 if none or its chunk isn't loaded
static inline byte terrain_block_data_at(ecs* world, entity terrain, int3 block) {
    byte3 local;
    const entity chunk = terrain_chunk_local(world, terrain, block, &local);
    if (!chunk || !zox_has(chunk, BlockDatas)) {
        return 0;
    }
    spinlock* lock = zox_octree_lock(world, chunk);
    zox_octree_lock_begin(lock);
    const byte data = get_block_data(zox_get(chunk, BlockDatas), local);
    zox_octree_lock_end(lock);
    return data;
}

// the realm's block for a voxel value, 0 for air or none
static inline entity realm_voxel_block(ecs* world, entity realm, int voxel) {
    const BlockLinks* blocks = zox_valid(realm) ? zox_get(realm, BlockLinks) : NULL;
    return blocks && voxel > 0 && voxel <= blocks->length ? blocks->value[voxel - 1] : 0;
}

// a block's size in blocks, 1 x 1 x 1 for most
static inline int3 block_size_of(ecs* world, entity block) {
    return zox_valid(block) && zox_has(block, BlockSize) ? zox_getv(block, BlockSize) : (int3) { 1, 1, 1 };
}

static inline byte block_is_multi(int3 size) {
    return size.x > 1 || size.y > 1 || size.z > 1;
}

// a sized block's base from any of its parts (itself, or a filler back by its offset): its block kind, 0 if none
static inline entity multi_block_base_at(ecs* world, entity terrain, entity realm, int3 block, int3* base) {
    entity b = realm_voxel_block(world, realm, terrain_voxel_at(world, terrain, block));
    *base = block;
    if (zox_valid(b) && zox_has(b, BlockFiller)) {
        const byte data = terrain_block_data_at(world, terrain, block);
        if (!data) {
            return 0;
        }
        *base = int3_add(block, block_offset_decode(data));
        b = realm_voxel_block(world, realm, terrain_voxel_at(world, terrain, *base));
    }
    return zox_valid(b) ? b : 0;
}

// is a voxel on (its chunk's ActiveOctree: a door open, a gravity cube on), 0 if not or its chunk isn't loaded
static inline byte terrain_active_at(ecs* world, entity terrain, int3 block) {
    byte3 local;
    const entity chunk = terrain_chunk_local(world, terrain, block, &local);
    if (!chunk || !zox_has(chunk, ActiveOctree)) {
        return 0;
    }
    spinlock* lock = zox_octree_lock(world, chunk);
    zox_octree_lock_begin(lock);
    const byte value = getv_ActiveOctree(zox_get(chunk, ActiveOctree), zox_getv(chunk, NodeDepth), local);
    zox_octree_lock_end(lock);
    return value;
}

// a chunk's own data changed with no voxel's (a door toggled, a sign reworded): saved as edited
//  - SaveDirty saves it (chunk3_save_dirty_system): the chunk saves only on a voxel's change (ChunkUpdate) otherwise, a
//    door toggled kept the state it had at its chunk's last edit (it loaded open, shut after)
static inline void chunk_edited(ecs* world, entity chunk) {
    if (!zox_has(chunk, Edited)) {
        zox_add(chunk, Edited);
    }
    if (!zox_has(chunk, SaveDirty)) {
        zox_add(chunk, SaveDirty);
    }
}

// switches a voxel on or off straight in its chunk (its voxel stays), the chunk saved (chunk_edited)
static inline byte terrain_set_active(ecs* world, entity terrain, int3 block, byte value) {
    byte3 local;
    const entity chunk = terrain_chunk_local(world, terrain, block, &local);
    if (!chunk || !zox_has(chunk, ActiveOctree)) {
        return 0;
    }
    spinlock* lock = zox_octree_lock(world, chunk);
    zox_octree_lock_begin(lock);
    ActiveOctree* actives = zox_getm(chunk, ActiveOctree);
    set_ActiveOctree(actives, zox_getv(chunk, NodeDepth), local, value);
    zox_octree_lock_end(lock);
    chunk_edited(world, chunk);
    return 1;
}

// switches a block on or off (a door open, a gravity cube on): every part of it in its chunk's ActiveOctree; returns
//  1 if it's on now
//  - from a worker too (block_activate_system): each part under its chunk's lock
byte block_toggle(ecs* world, entity terrain, entity realm, int3 base) {
    const byte on = !terrain_active_at(world, terrain, base);
    const byte direction = block_data_direction(terrain_block_data_at(world, terrain, base));
    const int3 size = block_size_of(world, realm_voxel_block(world, realm, terrain_voxel_at(world, terrain, base)));
    for (int x = 0; x < size.x; x++)
    for (int y = 0; y < size.y; y++)
    for (int z = 0; z < size.z; z++) {
        terrain_set_active(world, terrain, int3_add(base, block_direction_offset(direction, (int3) { x, y, z })), on);
    }
    return on;
}

// a solid block (its collider) at a world block position, as collisions see it: an open door's parts aren't
//  (zox_block_open switched on, intersect2.c collision_block_solid); they held a headset's view out of an open doorway
static inline byte block_is_solid_at(ecs* world, entity terrain, entity realm, int3 block) {
    const entity b = realm_voxel_block(world, realm, terrain_voxel_at(world, terrain, block));
    const byte collider = !zox_valid(b) ? zox_block_air : zox_has(b, BlockCollider) ? zox_getv(b, BlockCollider) : zox_block_solid;
    return collider != zox_block_air && (collider != zox_block_open || !terrain_active_at(world, terrain, block));
}

// does a block (value) fit at base turned to direction: every voxel of its box air (grass is never replaced: aimed at,
//  the block goes before it, item_place_aim), and a sized one stood on ground, solid under each of its bottom cells
//  - the rules of a place (multi_block_place) and of its preview (placement_gizmo_system)
byte multi_block_fits(ecs* world, entity terrain, entity realm, int3 base, byte value, byte direction) {
    const int3 size = block_size_of(world, realm_voxel_block(world, realm, value));
    for (int x = 0; x < size.x; x++)
    for (int y = 0; y < size.y; y++)
    for (int z = 0; z < size.z; z++) {
        const int3 o = block_direction_offset(direction, (int3) { x, y, z });
        if (terrain_voxel_at(world, terrain, int3_add(base, o)) != 0) {
            return 0;
        }
        // half a bed hung over air
        if (block_is_multi(size) && !y && !block_is_solid_at(world, terrain, realm, int3_add(base, (int3) { o.x, o.y - 1, o.z }))) {
            return 0;
        }
    }
    return 1;
}

// places a block at base, a sized one turned to direction with its fillers; 0 unless it fits (multi_block_fits)
//  - a player's (activate): its edits are shared with its room (zox_voxel_origin_player)
//  - a single one's block data is data (a pointed block's way, block_pointing), 0 for none
byte multi_block_place(ecs* world, entity terrain, entity realm, int3 base, byte value, byte direction, byte data) {
    if (!multi_block_fits(world, terrain, realm, base, value, direction)) {
        return 0;
    }
    const int3 size = block_size_of(world, realm_voxel_block(world, realm, value));
    if (!block_is_multi(size)) {
        return terrain_queue_voxel_from(world, terrain, base, value, data, zox_voxel_origin_player);
    }
    const byte filler = block_filler_voxel(world, realm, realm_voxel_block(world, realm, value));
    if (!filler) {
        zox_loge("[multi_block_place] the realm has no filler block");
        return 0;
    }
    for (int x = 0; x < size.x; x++)
    for (int y = 0; y < size.y; y++)
    for (int z = 0; z < size.z; z++) {
        const int3 o = block_direction_offset(direction, (int3) { x, y, z });
        if (!x && !y && !z) {
            terrain_queue_voxel_from(world, terrain, base, value, 1 + direction, zox_voxel_origin_player);
        } else {
            terrain_queue_voxel_from(world, terrain, int3_add(base, o), filler, block_offset_encode(int3_scale(o, -1)),
                zox_voxel_origin_player);
        }
    }
    return 1;
}

// a block that stands on the one under it: a bed's or door's part, or a model you walk through (grass, flowers,
//  debris, a sign on its stick), it goes when that does; not one hung on a side: it stays, as a table does
static inline byte block_needs_ground(ecs* world, entity block) {
    return zox_valid(block) && !zox_has(block, BlockSignMounted) &&
        (zox_has(block, BlockFiller) || block_is_multi(block_size_of(world, block)) ||
        (zox_has(block, BlockVox) && zox_has(block, BlockCollider) && zox_getv(block, BlockCollider) == zox_block_air));
}

// a part of a sized block was removed (old its voxel, old_data its block data): removes the rest
//  - and what stood on it (block_needs_ground): grass, flowers, a bed's part
void multi_block_removed(ecs* world, entity terrain, entity realm, int3 position, byte old, byte old_data) {
    const int3 above = { position.x, position.y + 1, position.z };
    if (block_needs_ground(world, realm_voxel_block(world, realm, terrain_voxel_at(world, terrain, above)))) {
        terrain_queue_voxel(world, terrain, above, 0, 0);
    }
    const entity block = realm_voxel_block(world, realm, old);
    if (!zox_valid(block)) {
        return;
    }
    if (zox_has(block, BlockFiller)) {
        // its base, back by its offset
        if (old_data) {
            const int3 base = int3_add(position, block_offset_decode(old_data));
            if (block_is_multi(block_size_of(world, realm_voxel_block(world, realm, terrain_voxel_at(world, terrain, base))))) {
                terrain_queue_voxel(world, terrain, base, 0, 0);
            }
        }
        return;
    }
    if (!block_is_multi(block_size_of(world, block))) {
        return;
    }
    // its fillers: those round it whose offsets lead back here
    const byte filler = block_filler_voxel(world, realm, block);
    const int r = block_offset_range;
    for (int x = -r; x <= r; x++)
    for (int y = -r; y <= r; y++)
    for (int z = -r; z <= r; z++) {
        const int3 part = { position.x + x, position.y + y, position.z + z };
        if (!(x || y || z) || terrain_voxel_at(world, terrain, part) != filler) {
            continue;
        }
        const byte data = terrain_block_data_at(world, terrain, part);
        if (data && int3_equals(int3_add(part, block_offset_decode(data)), position)) {
            terrain_queue_voxel(world, terrain, part, 0, 0);
        }
    }
}
