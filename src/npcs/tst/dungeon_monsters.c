// tst: dungeon_monsters, a dungeon's monster rooms spawn their monsters as a chunk holding their floor spawns its npcs
//  (sys/spawn.c npcs_spawn_dungeon_monsters)
//  - a realm of its own (zox_tst_npc_world), a bare region (done generating) holding one dungeon laid in the void
//    (y 1000, nothing streams there), its layout and roles spawned (dungeons ins/layout.c); a bare chunk over the
//    floor of its first monster room
//  - spawned: as many monsters as its monster rooms with floor in the chunk hold (DungeonMonsters), each a Monster
//    type, each standing on its room's floor in the chunk; spawned again with them alive: none
//  - all but one despawned and spawned again: the rest back at the same spots (from the chunk's seed, every draw
//    made for the one alive too, skipped); a chunk no monster room's floor is in: none
//  - run: bash bsh/tst.sh dungeon_monsters
#define zox_tst_dmon_floor 1000
static byte zox_tst_dmon_stage = 0;
static entity zox_tst_dmon_region, zox_tst_dmon_chunk;
static DungeonLayout zox_tst_dmon_layout;
static int3 zox_tst_dmon_chunk_block;
static int zox_tst_dmon_expected, zox_tst_dmon_spawned, zox_tst_dmon_again, zox_tst_dmon_far, zox_tst_dmon_respawned;
static float3 zox_tst_dmon_spots[64];
static int zox_tst_dmon_spots_count, zox_tst_dmon_moved, zox_tst_dmon_kept;

static inline int zox_tst_dmon_spawn(ecs* world, entity chunk, int3 chunk_block) {
    entity types[zox_realm_characters_max];
    const uint count = zox_get_links(world, zox_tst_world_realm, CharacterLinks, types, zox_realm_characters_max);
    return npcs_spawn_dungeon_monsters(world, chunk, zox_tst_world_realm, zox_tst_world_terrain, zox_tst_dmon_region,
        chunk_block, 16, zox_getv(zox_tst_world_terrain, BlockScale), 4242, types, count, 0, 1);
}

static inline int zox_tst_dmon_linked(ecs* world, entity chunk, float3* spots, int max) {
    int count = 0;
    zox_each_link(world, chunk, ChunkCharacters, npc) {
        if (zox_valid(npc) && count < max) {
            spots[count++] = zox_getv(npc, HomePosition);
        }
    }
    return count;
}

byte zox_tst_dungeon_monsters_ready(ecs* world) {
    entity realm, terrain;
    if (!zox_tst_npc_world(world, &realm, &terrain)) {
        return 0;
    }
    if (zox_tst_dmon_stage == 0) {
        zox_tst_dmon_region = zox_new();
        zox_setv(zox_tst_dmon_region, GenerateRegion, zox_generate_region_end);
        const int2 center = { 40, -40 };
        const byte2 zone = { 100, 100 };
        const lint seed = 777;
        dungeon_layout(&zox_tst_dmon_layout, seed, center, zone, zox_tst_dmon_floor);
        dungeon_layout_roles(&zox_tst_dmon_layout, seed);
        const entity dungeon = spawn_dungeon(world, prefab_dungeon, zox_tst_dmon_region, seed, center, zone);
        spawn_dungeon_layout(world, dungeon, &zox_tst_dmon_layout);
        // the chunk over its first monster room's floor, and what it should spawn: every monster room's floor there
        byte first = 0;
        while (first < zox_tst_dmon_layout.rooms_count && !(zox_tst_dmon_layout.room_roles[first] & dungeon_role_monsters)) {
            first++;
        }
        const DungeonBox* room = &zox_tst_dmon_layout.rooms[first < zox_tst_dmon_layout.rooms_count ? first : 0];
        zox_tst_dmon_chunk_block = (int3) { floor_div(room->min.x, 16) * 16, floor_div(room->min.y, 16) * 16, floor_div(room->min.z, 16) * 16 };
        const int3 high = int3_add(zox_tst_dmon_chunk_block, int3_single(15));
        for (byte r = 0; r < zox_tst_dmon_layout.rooms_count; r++) {
            const DungeonBox* box = &zox_tst_dmon_layout.rooms[r];
            const DungeonBox floor = { box->min, { box->size.x, 1, box->size.z } };
            if ((zox_tst_dmon_layout.room_roles[r] & dungeon_role_monsters) && dungeon_box_overlaps(&floor, zox_tst_dmon_chunk_block, high, 0)) {
                zox_tst_dmon_expected += zox_tst_dmon_layout.room_monsters[r];
            }
        }
        zox_tst_dmon_chunk = zox_new();
        zox_tst_dmon_spawned = zox_tst_dmon_spawn(world, zox_tst_dmon_chunk, zox_tst_dmon_chunk_block);
        zox_tst_dmon_again = zox_tst_dmon_spawn(world, zox_tst_dmon_chunk, zox_tst_dmon_chunk_block);
        // a chunk under the dungeon, no floor in it
        const entity far_chunk = zox_new();
        zox_tst_dmon_far = zox_tst_dmon_spawn(world, far_chunk, int3_add(zox_tst_dmon_chunk_block, (int3) { 0, -64, 0 }));
        zox_delete(far_chunk);
        zox_tst_dmon_stage = 1;
        return 0;
    }
    if (zox_tst_dmon_stage == 1) {
        // where they stand, then all despawned, then spawned again
        zox_tst_dmon_spots_count = zox_tst_dmon_linked(world, zox_tst_dmon_chunk, zox_tst_dmon_spots, 64);
        // all but the first despawned (as a chunk's unloaded npcs are): the first, alive, keeps its home
        entity npcs[64];
        int npcs_count = 0;
        zox_each_link(world, zox_tst_dmon_chunk, ChunkCharacters, npc) {
            if (zox_valid(npc) && npcs_count < 64) {
                npcs[npcs_count++] = npc;
            }
        }
        for (int i = 1; i < npcs_count; i++) {
            zox_delete(npcs[i]);
        }
        zox_tst_dmon_kept = npcs_count > 0;
        zox_tst_dmon_stage = 2;
        return 0;
    }
    if (zox_tst_dmon_stage == 2) {
        zox_tst_dmon_respawned = zox_tst_dmon_spawn(world, zox_tst_dmon_chunk, zox_tst_dmon_chunk_block);
        float3 spots[64];
        const int count = zox_tst_dmon_linked(world, zox_tst_dmon_chunk, spots, 64);
        for (int i = 0; i < count; i++) {
            byte found = 0;
            for (int k = 0; k < zox_tst_dmon_spots_count && !found; k++) {
                found = float3_distance(spots[i], zox_tst_dmon_spots[k]) < 0.001f;
            }
            zox_tst_dmon_moved += !found;
        }
        zox_tst_dmon_stage = 3;
        return 0;
    }
    return 1;
}

void zox_tst_dungeon_monsters_check(ecs* world) {
    zox_log("[tst] [metric] dungeon_monsters expected [%i] spawned [%i], again [%i], far [%i], respawned [%i]",
        zox_tst_dmon_expected, zox_tst_dmon_spawned, zox_tst_dmon_again, zox_tst_dmon_far, zox_tst_dmon_respawned);
    zox_tst_check(zox_tst_dmon_expected > 0, "seed 777's chunk holds no monster room's floor");
    zox_tst_check(zox_tst_dmon_spawned == zox_tst_dmon_expected, "spawned [%i] monsters, its rooms hold [%i]",
        zox_tst_dmon_spawned, zox_tst_dmon_expected);
    zox_tst_check(!zox_tst_dmon_again, "spawned [%i] more while they were alive", zox_tst_dmon_again);
    zox_tst_check(!zox_tst_dmon_far, "a chunk with no monster room's floor spawned [%i]", zox_tst_dmon_far);
    zox_tst_check(zox_tst_dmon_respawned == zox_tst_dmon_expected - zox_tst_dmon_kept && !zox_tst_dmon_moved,
        "spawned again [%i], [%i] at other spots", zox_tst_dmon_respawned, zox_tst_dmon_moved);
    // each a monster on its room's floor, in the chunk
    const float scale = zox_getv(zox_tst_world_terrain, BlockScale);
    int not_monsters = 0, off_floor = 0;
    zox_each_link(world, zox_tst_dmon_chunk, ChunkCharacters, npc) {
        if (!zox_valid(npc)) {
            continue;
        }
        not_monsters += !zox_has(npc, Monster);     // its type its prefab, its tags inherited
        const int3 block = real_position_to_block_position(zox_getv(npc, HomePosition), scale);
        byte on = 0;
        for (byte r = 0; r < zox_tst_dmon_layout.rooms_count && !on; r++) {
            const DungeonBox* room = &zox_tst_dmon_layout.rooms[r];
            on = (zox_tst_dmon_layout.room_roles[r] & dungeon_role_monsters) && block.y == room->min.y &&
                dungeon_box_has(room, block);
        }
        on = on && block.x >= zox_tst_dmon_chunk_block.x && block.x < zox_tst_dmon_chunk_block.x + 16 &&
            block.z >= zox_tst_dmon_chunk_block.z && block.z < zox_tst_dmon_chunk_block.z + 16;
        off_floor += !on;
    }
    zox_tst_check(!not_monsters, "[%i] spawned weren't monsters", not_monsters);
    zox_tst_check(!off_floor, "[%i] spawned off their room's floor in the chunk", off_floor);
}

void zox_tsts_dungeon_monsters(ecs* world) {
    zox_tst_add("dungeon_monsters", zox_tst_dungeon_monsters_ready, zox_tst_dungeon_monsters_check, 120);
    zox_tst_set_setup("dungeon_monsters", NULL, 1);
}
