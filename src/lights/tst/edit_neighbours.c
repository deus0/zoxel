// tst: edit_neighbours, an edit meshes again only the neighbours whose faces it can change (meshing3/sys/trigger.c,
//  ChunkEditSides): a block placed inside a chunk rebuilds no neighbour's faces (they're relit, not rebuilt), one on its
//  edge rebuilds the neighbour past that edge and no other
//  - a chunk3 parent's top layer (chunk3_parent.c): a block in the middle chunk and each of its x neighbours so they
//    have meshes, then another inside the middle chunk, then one on its +x edge
//  - each edit watched till the chunks settle: which neighbours' meshes had BuildMesh
//  - run: bash bsh/tst.sh edit_neighbours
byte zox_tst_eneigh_stage = 0;
byte zox_tst_eneigh_rebuilt[3][2];  // by edit (setup, inside, edge): the -x and +x neighbours rebuilt their faces
byte zox_tst_eneigh_middle[3];      // the middle chunk rebuilt its own

static inline byte zox_tst_eneigh_building(ecs* world, int3 position) {
    entity meshes[zox_chunk_meshes_max];
    const uint count = get_chunk_meshes(world, zox_tst_chunk_at(world, position), meshes);
    byte building = 0;
    for (uint i = 0; i < count; i++) {
        building |= zox_has(meshes[i], BuildMesh);
    }
    return building;
}

static inline void zox_tst_eneigh_place(ecs* world, int3 chunk, byte3 position) {
    const byte solid = zox_tst_chunks_block(world, zox_block_material_solid, 0);
    a_VoxelNodeQueue(zox_getm(zox_tst_chunk_at(world, chunk), VoxelNodeQueue), (VoxelNodeUpdate) { .value = solid, .position = position });
}

byte zox_tst_edit_neighbours_ready(ecs* world) {
    // the edit being watched: its chunks' meshes rebuilding, till they settle
    if (zox_tst_chunks_parent && zox_tst_eneigh_stage) {
        const byte edit = zox_tst_eneigh_stage - 1;
        zox_tst_eneigh_rebuilt[edit][0] |= zox_tst_eneigh_building(world, (int3) { -1, 1, 0 });
        zox_tst_eneigh_rebuilt[edit][1] |= zox_tst_eneigh_building(world, (int3) { 1, 1, 0 });
        zox_tst_eneigh_middle[edit] |= zox_tst_eneigh_building(world, (int3) { 0, 1, 0 });
    }
    if (!zox_tst_chunk3_parent_ready(world)) {
        return 0;
    }
    zox_tst_progress(zox_tst_eneigh_stage);
    if (zox_tst_eneigh_stage == 0) {
        zox_tst_eneigh_place(world, (int3) { -1, 1, 0 }, (byte3) { 8, 6, 8 });
        zox_tst_eneigh_place(world, (int3) { 1, 1, 0 }, (byte3) { 8, 6, 8 });
        // the middle chunk shown before it's watched: a chunk's first mesh heals its neighbours (border_heal.c)
        zox_tst_eneigh_place(world, (int3) { 0, 1, 0 }, (byte3) { 4, 4, 4 });
    } else if (zox_tst_eneigh_stage == 1) {
        zox_tst_eneigh_place(world, (int3) { 0, 1, 0 }, (byte3) { 8, 6, 8 });
    } else if (zox_tst_eneigh_stage == 2) {
        const byte last = octree_size(zox_getv(zox_tst_chunk_at(world, (int3) { 0, 1, 0 }), NodeDepth)) - 1;
        zox_tst_eneigh_place(world, (int3) { 0, 1, 0 }, (byte3) { last, 6, 8 });
    } else {
        return 1;
    }
    zox_tst_eneigh_stage++;
    return 0;
}

void zox_tst_edit_neighbours_check(ecs* world) {
    zox_log("[tst] [metric] edit_neighbours: inside rebuilt -x [%i] +x [%i] middle [%i], edge rebuilt -x [%i] +x [%i] middle [%i]",
        zox_tst_eneigh_rebuilt[1][0], zox_tst_eneigh_rebuilt[1][1], zox_tst_eneigh_middle[1],
        zox_tst_eneigh_rebuilt[2][0], zox_tst_eneigh_rebuilt[2][1], zox_tst_eneigh_middle[2]);
    zox_tst_check(zox_tst_eneigh_stage == 3, "the edits didn't all settle (stage [%i])", zox_tst_eneigh_stage);
    zox_tst_check(zox_tst_eneigh_rebuilt[0][0] && zox_tst_eneigh_rebuilt[0][1], "the neighbours never built their blocks' meshes");
    zox_tst_check(zox_tst_eneigh_middle[1], "the block inside the middle chunk didn't rebuild its mesh");
    zox_tst_check(!zox_tst_eneigh_rebuilt[1][0] && !zox_tst_eneigh_rebuilt[1][1],
        "a block inside the middle chunk rebuilt its neighbours' faces (-x [%i] +x [%i])", zox_tst_eneigh_rebuilt[1][0],
        zox_tst_eneigh_rebuilt[1][1]);
    zox_tst_check(zox_tst_eneigh_middle[2], "the block on the middle chunk's edge didn't rebuild its mesh");
    zox_tst_check(zox_tst_eneigh_rebuilt[2][1], "a block on the middle chunk's +x edge didn't rebuild the +x neighbour's faces");
    zox_tst_check(!zox_tst_eneigh_rebuilt[2][0], "a block on the middle chunk's +x edge rebuilt the -x neighbour's faces");
}
