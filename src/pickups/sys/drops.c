// a dying character's body parts, rarely one dropped, more rarely two (it dropped its whole body, 2026-11-23)
//  - roll is 0 to 99; a player drops all its other items (gear, its inventory) too, an npc one of the lot (drop_pick)
#define drop_body_part_chance 8         // in a hundred, one part
#define drop_body_parts_two_chance 2    // in a hundred, two
static inline byte body_parts_dropped(int roll) {
    return roll < drop_body_parts_two_chance ? 2 : roll < drop_body_part_chance ? 1 : 0;
}

// A drop entry of a character prefab (its death's loot) or a smashable block kind (BlockSmash). A non-fragmenting child
//  keeps the data on it.
void spawn_character_drop(ecs* world, entity character, entity item, byte chance, byte quantity) {
    const entity drop = zox_new();
    zox_set_parent_non_fragment(world, drop, character);
    zox_set_link(world, drop, ItemLink, item);
    zox_setv(drop, SpawnChance, chance);
    zox_setv(drop, Quantity, quantity);
}

// drops what meta's entries roll, by a seed
static void drop_entries(ecs* world, entity meta, entity realm, entity terrain, float3 position, uint seed) {
    if (!zox_valid(meta)) {
        return;
    }
    iter entries = zox_children(world, meta);
    while (zox_children_next(entries)) {
        for (int i = 0; i < entries.count; i++) {
            const entity entry = entries.entities[i];
            if (!zox_has(entry, SpawnChance) || !zox_has(entry, Quantity)) {
                continue;
            }
            const entity item = zox_get_link(world, entry, ItemLink);
            if (zox_valid(item) && seed_next(&seed) % 100 < zox_getv(entry, SpawnChance)) {
                const entity pickup = spawn_item_world_from_meta(world, realm, terrain, item, position, item_pickup_scale);
                zox_setv(pickup, Quantity, zox_getv(entry, Quantity));
            }
        }
    }
}

// one of a character's items, picked by its rarity: each weight is 8 - its rarity level, at least 1, the roll
//  from the character's seed (never zox_rand), so the same character always drops the same kind of thing
static inline uint drop_pick(const byte* rarities, uint count, uint seed) {
    uint total = 0;
    for (uint i = 0; i < count; i++) {
        total += int_max(1, 8 - rarities[i]);
    }
    uint roll = seed_next(&seed) % total, pick = 0;
    while (roll >= (uint) int_max(1, 8 - rarities[pick])) {
        roll -= int_max(1, 8 - rarities[pick]);
        pick++;
    }
    return pick;
}

// NOTE: For now we just drop BlockItems!
// we should drop from actions too!
// TODO: Reparent the item to the new world item object
// proces if i die
void character_item_drop_system(iter* it) {
    byte dbg_log = 0;
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Position3D);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Position3D, position);
        uint capacity = zox_children_capacity;
        entity items[capacity];
        uint items_length = zox_get_children_by_id(
            world,
            e,
            items,
            capacity,
            zox_id(Item));
        const entity realm = zox_get_link(world, e, RealmLink);
        const entity terrain = zox_get_link(world, e, TerrainLink);
        drop_entries(world, zox_get_prefab(world, e), realm, terrain, position->value, zox_rand());
        if (!items_length) {
            continue;
        }
        if (dbg_log) {
            zox_log("Character dropping [%i] items", items_length);
        }
        // its body parts kept aside, a few picked at random to drop (body_parts_dropped)
        entity parts[capacity];
        uint parts_length = 0, kept = 0;
        for (uint j = 0; j < items_length; j++) {
            if (zox_valid(items[j]) && zox_has_id(items[j], BodyPart)) {
                parts[parts_length++] = items[j];
            } else {
                items[kept++] = items[j];
            }
        }
        for (byte k = body_parts_dropped(zox_rand() % 100); k && parts_length; k--) {
            const uint pick = zox_rand() % parts_length;
            items[kept++] = parts[pick];
            parts[pick] = parts[--parts_length];
        }
        items_length = kept;
        // an npc drops one item, picked by its rarity (drop_pick), by its seed; a player character drops everything
        if (!zox_has(e, PlayerCharacter) && items_length > 1) {
            byte rarities[items_length];
            for (uint j = 0; j < items_length; j++) {
                rarities[j] = rarity_level(world, items[j]);
            }
            const uint pick = drop_pick(rarities, items_length, zox_has(e, Seed) ? (uint) zox_getv(e, Seed) : 0);
            items[0] = items[pick];
            items_length = 1;
        }
        for (int j = 0; j < items_length; j++) {
            entity item = items[j];
            if (!zox_valid(item)) {
                continue;
            }
            spawn_item_world(
                world,
                realm,
                terrain,
                item,
                position->value,
                item_pickup_scale);
            if (dbg_log) {
                zox_log("  - [%s]", zox_getn(item));
            }
        }
        // destroy voxel sound
        // spawn_sound_generated(world, prefab_sound_generated, instrument_piano, note_frequencies[24 + zox_rand() % 6], 0.4, 1.2f);
    }
    zox_sys_on_end();
} zoxd_system(character_item_drop_system);

// SpawnS a pickup when removed
// TODO: This has 17ms try optimize it?
void terrain_item_drop_system(iter* it) {
    byte dbg_log = 0;
    zox_sys_on_begin();
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(VoxelNodeQueue);
    zox_sys_in(Position3D);
    zox_sys_in(BlockScale);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(VoxelNodeQueue, drops);
        zox_sys_i(Position3D, position);
        zox_sys_i(BlockScale, scale);
        if (!drops->count) {
            continue;
        }
#ifdef zox_safety_checks
        if (!scale->value) {
            zox_loge("Block Scale 0 in chunk [%s]",
                zox_getn(e));
            continue;
        }
#endif
        entity terrain = zox_get_parent(world, e);
#ifdef zox_safety_checks
        if (!zox_valid(terrain)) {
            zox_loge("Terrain Invalid [TerrainItemDropSystem]");
            continue;
        }
#endif
        entity realm = zox_get_parent(world, terrain);
#ifdef zox_safety_checks
        if (!zox_valid(realm)) {
            zox_loge("Realm Invalid [TerrainItemDropSystem]");
            continue;
        }
#endif
        const BlockLinks* blocks = zox_get(realm, BlockLinks);
        for (int j = drops->count - 1; j >= 0; j--) {
            VoxelNodeUpdate update = drops->ptr[j];
            // flowing water's own edits (filling, draining) drop nothing, nor its room's (the player who broke it
            //  got the drop, on its own machine)
            if (update.state != zox_voxel_queue_post || update.flowed || update.origin == zox_voxel_origin_net) {
                continue;
            }
            byte voxel = update.old_value;
            if (!voxel) {
                // zox_loge("Voxel Dropped is Air at [%ix%ix%i]", update.position.x, update.position.y, update.position.z);
                continue;
            }
            entity block = blocks->value[voxel - 1];
            if (!zox_valid(block)) {
                zox_loge("TerrainDrop: Block Invalid [%i]",
                    voxel - 1);
                continue;
            }
            // a part of a bed or door: the rest goes too, only its base drops it
            if (!update.value) {
                multi_block_removed(world, terrain, realm, chunk_block_position(world, e, update.position), voxel, update.old_data);
            }
            if (zox_has(block, BlockFiller) || zox_has(block, BlockWaterFlowing)) {
                continue;
            }
            const uint seed = zox_has(realm, Seed) ? (uint) zox_getv(realm, Seed) : 0;
            float3 positionf = byte3_to_float3(update.position);
            float3_scale_p(&positionf, scale->value);
            float3_add_float3_p(&positionf, position->value); // chunk
            float3_add_float3_p(&positionf, float3_single(scale->value * 0.5f));
            // a smashable one: what it held, not itself, the same for its place in its realm
            if (zox_has(block, BlockSmash)) {
                drop_entries(world, block, realm, terrain, positionf, position_seed(seed, chunk_block_position(world, e, update.position)));
                continue;
            }
            entity block_item = zox_get_link(world, block, ItemLink);
            if (!zox_valid(block_item)) {
                zox_logv("block [%s] has no item, dropping nothing", zox_get_name(block));
                continue;
            }
            // get positionf from local position and depth
            entity pickup = spawn_item_world_from_meta(
                world,
                realm,
                terrain,
                block_item,
                positionf,
                item_pickup_scale);
            /*entity pickup = spawn_pickup_block(
                world,
                block,
                positionf,
                item_pickup_scale).x;*/
            if (pickup) {
                zox_setv(pickup, Quantity, 1);
                zox_link(world, pickup, ItemLink, block_item);
            }
            if (dbg_log) {
                zox_log("Spawned block pickup at [%fx%fx%f] scale [%f]",
                    positionf.x,
                    positionf.y,
                    positionf.z,
                    scale->value);
            }
        }
    }
    zox_sys_on_end();
} zoxd_system(terrain_item_drop_system);

