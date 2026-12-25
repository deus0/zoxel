// tst: street_lights, a town's streets have lamps, a village's torches (sys/maps.c, sys/walls.c)
//  - two towns on flat ground, one a Village, a light's column in each by hand: their maps, then the chunk over their
//    ground built
//  - run: bash bsh/tst.sh street_lights
static const int2 zox_tst_sl_columns[2] = { { 13, 8 }, { 45, 8 } };     // past its square, in its wall
static const int zox_tst_sl_ground = 20;
static byte zox_tst_sl_stage;
static entity zox_tst_sl_tunks[2], zox_tst_sl_chunks[2];

static byte zox_tst_street_lights_ready(ecs* world) {
    const entity terrain = zox_tst_world_ready(world);
    if (!terrain) {
        return 0;
    }
    zox_tst_progress(zox_tst_sl_stage);
    const byte depth = zox_getv(terrain, NodeDepth);
    if (zox_tst_sl_stage == 0) {
        const entity region = zox_tst_town_regions(world, terrain);
        for (byte i = 0; i < 2; i++) {
            const int x = i * 2;     // its tunk
            const entity town = spawn_town(world, prefab_town, region, 666, (int2) { x * octree_size(depth) + 8, 8 }, (byte2) { 16, 16 }, 4, 1);
            zox_setv(town, GenerateTown, 0);
            add_to_StreetLamps(zox_getm(town, StreetLamps), zox_tst_sl_columns[i]);
            if (i) {
                zox_add(town, Village);
            }
            zox_tst_sl_tunks[i] = zox_tst_town_tunk(world, terrain, region, (int2) { x, 0 }, zox_tst_sl_ground);
            const entity chunk = spawn_chunk3_parent_chunk(world, prefab_chunk_lit, terrain, (int3) { x, 1, 0 }, depth);
            zox_add(chunk, TerrainChunk);
            zox_add(chunk, SunnyChunk);
            zox_set_link(world, chunk, TunkLink, zox_tst_sl_tunks[i]);
            zox_tst_sl_chunks[i] = chunk;
        }
        zox_tst_sl_stage++;
        return 0;
    }
    const entity* waits = zox_tst_sl_stage == 1 ? zox_tst_sl_tunks : zox_tst_sl_chunks;
    zox_tst_waiting = zox_tst_sl_stage == 1 ? "the towns' maps" : "their chunks";
    if (zox_has(waits[0], Generating) || zox_has(waits[1], Generating)) {
        return 0;
    }
    if (zox_tst_sl_stage++ == 1) {
        for (byte i = 0; i < 2; i++) {
            zox_tst_generate_from(world, zox_tst_sl_chunks[i], NULL, 0);
        }
        return 0;
    }
    return 1;
}

static void zox_tst_street_lights_check(ecs* world) {
    const entity terrain = zox_tst_world_terrain;
    const entity realm = zox_get_parent(world, terrain);
    const int lamp = town_block_index(world, realm, zox_id(BlockLamp)), filler = town_block_index(world, realm, zox_id(BlockFiller));
    const int torch = town_block_index(world, realm, zox_id(BlockTorch));
    zox_tst_check(lamp && filler && torch, "the realm lacks a lamp [%i], filler [%i] or torch [%i]", lamp, filler, torch);
    const int expected[2][3] = { { lamp, filler, filler }, { torch, 0, 0 } };
    for (byte i = 0; i < 2; i++) {
        const int2 c = zox_tst_sl_columns[i];
        int at[3];
        for (byte h = 0; h < 3; h++) {
            at[h] = terrain_voxel_at(world, terrain, (int3) { c.x, zox_tst_sl_ground + 1 + h, c.y });
        }
        zox_tst_check(at[0] == expected[i][0] && at[1] == expected[i][1] && at[2] == expected[i][2],
            "a [%s]'s light is [%i %i %i], not [%i %i %i]", i ? "village" : "town", at[0], at[1], at[2],
            expected[i][0], expected[i][1], expected[i][2]);
    }
}
