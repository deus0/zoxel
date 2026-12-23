// tst: block_smash, a smashable block's life (fun/smash.c) in the all air chunk (terrains tst air_chunk.c)
//  - the fixture's single vox block made a hollow box (BlockSmash, health 5, three drop entries of a coin: two always, one
//    never), one placed on a floor of ground blocks
//  - hit: its gaps drawn in its vode's place, voxels of its model gone, chips flying off; hit harder, more gone
//  - left alone it heals: never fewer voxels than before, then its vode shown again, its gaps and stats gone
//  - broken: pieces, their voxels together what its last frame leaves (the smallest bits left out), fewer than its model's,
//    none outside where it stood; its two coins, once
//  - the pieces fall and rest on the floor, then go
//  - every frame a 30th of a second, however slow the machine: 4 seconds' fall is the same steps on each
//  - run: bash bsh/tst.sh block_smash
#ifndef zox_module_universe     // its coins are the pickups module's, over this one
#define zox_tst_bs_dt (1.0 / 30)
static byte zox_tst_bs_stage = 0;
static int zox_tst_bs_frames = 0;
static double zox_tst_bs_time = 0;     // simulated seconds since its stage began
static entity zox_tst_bs_chunk = 0, zox_tst_bs_vode = 0;
static byte3 zox_tst_bs_at;
static int zox_tst_bs_whole, zox_tst_bs_first, zox_tst_bs_second, zox_tst_bs_healing, zox_tst_bs_chips;

static int zox_tst_bs_voxels(ecs* world, entity e) {
    const byte depth = zox_getv(e, NodeDepth);
    const int length = octree_size(depth);
    int count = 0;
    for (int x = 0; x < length; x++) for (int y = 0; y < length; y++) for (int z = 0; z < length; z++) {
        count += getv_VoxelNode(zox_get(e, VoxelNode), depth, (byte3) { x, y, z }) != 0;
    }
    return count;
}

// the fixture's block made a hollow box that smashes, with its drops
static void zox_tst_bs_block(ecs* world) {
    const entity block = zox_tst_vox_blocks[zox_tst_vox_single], model = zox_tst_vox_models[zox_tst_vox_single];
    const byte depth = zox_getv(model, NodeDepth);
    const int length = octree_size(depth), wall = length / 16;
    VoxelNode* voxels = zox_getm(model, VoxelNode);
    for (int x = 0; x < length; x++) for (int y = 0; y < length; y++) for (int z = 0; z < length; z++) {
        const byte inside = x >= wall && y >= wall && z >= wall && x < length - wall && y < length - wall && z < length - wall;
        set_VoxelNode(voxels, depth, (byte3) { x, y, z }, inside ? 0 : 1 + (y / 4 & 1));
    }
    optimize_reduce_VoxelNode(voxels);
    zox_setv(model, ChunkSize, int3_single(length));
    zox_add(model, VoxelNodeDirty);
    zox_tst_bs_whole = zox_tst_bs_voxels(world, model);
    zox_add(block, BlockSmash);
    zox_setv(block, BlockHealth, ((float2) { 5, 5 }));
    const entity coin = zox_new();
    zox_add(coin, Item);
    zox_add(coin, Coin);
    zox_setv(coin, ByteValue, 1);
    zox_setv(coin, Quantity, 1);
    zox_make_prefab(coin);
    const byte chances[] = { 100, 0, 100 };
    for (byte i = 0; i < 3; i++) {
        spawn_character_drop(world, block, coin, chances[i], 1);
    }
    // blocks heal by the realm's health regen
    if (!get_realm_stat_by_id(world, zox_tst_world_realm, zox_id(StatHealth))) {
        const entity health = zox_prefab_from_parent(world, prefab_stat_state);
        zox_add(health, StatHealth);
        zox_set_parent(world, health, zox_tst_world_realm);
        zox_set_unique_name(health, "fixture health");
        const entity regen = zox_prefab_from_parent(world, prefab_stat_regen);
        zox_set_parent(world, regen, zox_tst_world_realm);
        zox_link(world, regen, StatLink, health);
        zox_set_unique_name(regen, "fixture health regen");
    }
}

static inline entity zox_tst_bs_linked(ecs* world) {
    const VoxelNode* node = get_VoxelNode(zox_get(zox_tst_bs_chunk, VoxelNode), zox_getv(zox_tst_bs_chunk, NodeDepth), zox_tst_bs_at);
    return node && is_linked_VoxelNode(node) ? get_entity_VoxelNode(node) : 0;
}

static void zox_tst_bs_hit(ecs* world, float damage) {
    float3 side = zox_tst_air_position(world, zox_tst_bs_chunk, byte3_to_float3(zox_tst_bs_at));
    side.z += zox_getv(zox_tst_world_terrain, BlockScale) * 0.5f;
    damage_terrain_block(world, zox_tst_bs_chunk, zox_tst_bs_at, damage, side, (float3) { 0, 0, 1 });
}

static inline void zox_tst_bs_next(void) {
    zox_tst_bs_stage++;
    zox_tst_bs_time = 0;
}

// its gaps shown, on their frame: the voxels gone, -1 not yet
static int zox_tst_bs_gone(ecs* world, entity gaps) {
    if (!zox_valid(gaps) || zox_has(gaps, Invisible) || !zox_has(zox_tst_bs_vode, Invisible) ||
        zox_getv(gaps, ModelFrame) == 255 || zox_getv(gaps, ModelFrame) < zox_getv(gaps, ModelFrameTarget)) {
        return -1;
    }
    return zox_tst_bs_whole - zox_tst_bs_voxels(world, gaps);
}

static void zox_tst_bs_broken(ecs* world, const entity_array_d* pieces) {
    const float half = zox_getv(zox_tst_world_terrain, BlockScale) * 0.5f + 0.08f;     // a frame's fall and push on
    const float3 middle = zox_tst_air_position(world, zox_tst_bs_chunk, byte3_to_float3(zox_tst_bs_at));
    int voxels = 0, outside = 0;
    for (size_t i = 0; i < pieces->size; i++) {
        voxels += zox_tst_bs_voxels(world, pieces->data[i]);
        const float3 off = float3_sub(zox_getv(pieces->data[i], Position3D), middle);
        outside += fabsf(off.x) > half || fabsf(off.y) > half || fabsf(off.z) > half;
    }
    entity_array_d* pickups = zox_each_collect(world, zox_id(Pickup));
    const int coins = pickups->size;
    dispose_entity_array_d(pickups);
    zox_log("[tst] [metric] block_smash [%i] pieces of [%i] voxels of its [%i], [%i] coins", (int) pieces->size, voxels, zox_tst_bs_whole, coins);
    zox_tst_check(pieces->size >= 4, "it broke in [%i] pieces", (int) pieces->size);
    zox_tst_check(voxels < zox_tst_bs_whole - zox_tst_bs_second && voxels > zox_tst_bs_whole / 3,
        "its pieces are [%i] voxels of [%i]", voxels, zox_tst_bs_whole);
    zox_tst_check(!outside, "[%i] pieces start outside where it stood", outside);
    zox_tst_check(coins == 2, "it dropped [%i] coins, not 2", coins);
}

static void zox_tst_bs_rested(ecs* world, const entity_array_d* pieces) {
    const float floor = zox_tst_air_position(world, zox_tst_bs_chunk, byte3_to_float3(zox_tst_bs_at)).y -
        zox_getv(zox_tst_world_terrain, BlockScale) * 0.5f;
    int high = 0, moving = 0;
    for (size_t i = 0; i < pieces->size; i++) {
        const entity e = pieces->data[i];
        const float up = zox_getv(e, Position3D).y - floor;
        high += up < 0 || up > float3_length(zox_getv(e, Bounds3D)) + 0.02f;
        moving += float3_length(zox_getv(e, Velocity3D)) > 0.05f;
        zox_setv(e, DestroyInTime, 0.5);
    }
    zox_tst_check(pieces->size && !high, "[%i] of [%i] pieces aren't on the floor", high, (int) pieces->size);
    zox_tst_check(!moving, "[%i] pieces still move", moving);
}

byte zox_tst_block_smash_ready(ecs* world) {
    if (!zox_tst_bs_chunk) {
        const entity chunk = zox_tst_air_chunk(world);
        if (!chunk) {
            return 0;
        }
        zox_tst_bs_block(world);
        zox_tst_bs_at = (byte3) { 8, 8, 8 };
        VoxelNodeQueue* queue = zox_getm(chunk, VoxelNodeQueue);
        for (byte x = 5; x <= 11; x++) for (byte z = 5; z <= 11; z++) {
            a_VoxelNodeQueue(queue, (VoxelNodeUpdate) { .value = zox_tst_vox_ground(world), .position = { x, 7, z } });
        }
        a_VoxelNodeQueue(queue, (VoxelNodeUpdate) { .value = zox_tst_vox_value(world, zox_tst_vox_single), .position = zox_tst_bs_at });
        zox_tst_bs_chunk = chunk;
        return 0;
    }
    zox_delta_time_override = zox_tst_bs_dt;
    zox_delta_time_override_count = 2;
    zox_tst_bs_time += zox_tst_bs_dt;
    zox_tst_progress(zox_tst_bs_stage * 10000 + ++zox_tst_bs_frames);
    const entity gaps = zox_valid(zox_tst_bs_vode) ? smash_gaps(world, zox_tst_bs_vode) : 0;
    zox_tst_bs_chips = int_max(zox_tst_bs_chips, get_count_particle3Ds(world));
    if (zox_tst_bs_stage == 0) {
        zox_tst_waiting = "the block spawned";
        zox_tst_bs_vode = zox_tst_bs_linked(world);
        if (zox_valid(zox_tst_bs_vode) && !zox_has(zox_tst_bs_vode, MeshFading)) {
            zox_tst_bs_hit(world, 1);
            zox_tst_bs_next();
        }
        return 0;
    }
    if (zox_tst_bs_stage == 1) {
        zox_tst_waiting = "the first hit's gaps";
        zox_tst_bs_first = zox_tst_bs_gone(world, gaps);
        if (zox_tst_bs_first >= 0) {
            zox_tst_bs_hit(world, 2);
            zox_tst_bs_next();
        }
        return 0;
    }
    if (zox_tst_bs_stage == 2) {
        zox_tst_waiting = "the second hit's gaps";
        if (zox_getv(gaps, ModelFrameTarget) < 3) {
            return 0;
        }
        zox_tst_bs_second = zox_tst_bs_healing = zox_tst_bs_gone(world, gaps);
        if (zox_tst_bs_second >= 0) {
            zox_tst_bs_next();
        }
        return 0;
    }
    if (zox_tst_bs_stage == 3) {
        zox_tst_waiting = "it healed";
        if (zox_valid(gaps)) {
            const int gone = zox_tst_bs_whole - zox_tst_bs_voxels(world, gaps);
            zox_tst_check(gone <= zox_tst_bs_healing, "healing, [%i] voxels are gone, [%i] before", gone, zox_tst_bs_healing);
            zox_tst_bs_healing = gone;
            return 0;
        }
        const entity vode = zox_tst_bs_vode;
        zox_tst_check(!zox_has(vode, Invisible) && !zox_has(vode, SmashHit) && !zox_valid(block_health_stat(world, vode)) &&
            zox_tst_bs_linked(world) == vode, "healed, it isn't whole, shown and without stats");
        zox_tst_bs_hit(world, 100);
        zox_tst_bs_next();
        return 0;
    }
    entity_array_d* pieces = zox_each_collect(world, zox_id(SmashPiece));
    byte done = 0;
    if (zox_tst_bs_stage == 4) {
        zox_tst_waiting = "it broke";
        if (pieces->size) {
            zox_tst_bs_broken(world, pieces);
            zox_tst_bs_next();
        }
    } else if (zox_tst_bs_stage == 5) {
        zox_tst_waiting = "its pieces at rest";
        if (zox_tst_bs_time > 4) {
            zox_tst_check(!zox_valid(zox_tst_bs_vode) && !zox_tst_bs_linked(world), "its vode is still there");
            zox_tst_bs_rested(world, pieces);
            zox_tst_bs_next();
        }
    } else {
        zox_tst_waiting = "its pieces gone";
        done = !pieces->size;
    }
    dispose_entity_array_d(pieces);
    return done;
}

void zox_tst_block_smash_check(ecs* world) {
    (void) world;
    zox_log("[tst] [metric] block_smash gone [%i] at a hit, [%i] at two, [%i] chips at once", zox_tst_bs_first, zox_tst_bs_second, zox_tst_bs_chips);
    zox_tst_check(zox_tst_bs_stage == 6, "it stopped at stage [%i]", zox_tst_bs_stage);
    zox_tst_check(zox_tst_bs_first > 0 && zox_tst_bs_second > zox_tst_bs_first, "a hit took [%i] voxels, two [%i]", zox_tst_bs_first, zox_tst_bs_second);
    zox_tst_check(zox_tst_bs_chips > 0, "no chips flew off");
}
#endif
