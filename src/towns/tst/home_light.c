// tst: home_light, a town's home as generated is lit as its blocks are, and the same again saved and loaded (light
//  isn't saved, it's rebuilt at a loaded chunk's light stage)
//  - an all air chunk in the void (terrains tst air_chunk.c), sunlit: two huts written into its voxels as
//    town_walls_system writes them (build_home, build_in_chunk: no edit), then its light stage, as generation's
//    - a home: its windows, its door shut, its glow stone and table lamp
//    - a sealed room: the same home without windows (no way in for the sky)
//  - lit: the sealed room's sky light inside is darklight; the home's no brighter than through its windows (a step
//    into the window, one into the room); logs its sky light beside a window and at the far corner
//  - saved (SaveDirty, chunk3_save_dirty_system), its voxels emptied and loaded from the file over them, its light
//    wiped, its light stage as chunk3_load_system: each home's inside light, sky's and blocks', as it was built
//  - run: bash bsh/tst.sh home_light
// tst: home_light_border, a sealed room across two chunks, one made (lit) while the other's still generating
//  - the air chunk and the one at its +x, held at its towns stage (town_walls_system off): the room's half in the air
//    chunk written and lit, then the other half written and its light stage
//  - checks: the room's sky light inside is darklight in both halves (lit through the chunk not made yet, its half
//    kept the sky's light: a home half fully lit, loading a game)
//  - run: bash bsh/tst.sh home_light_border
#define zox_tst_hl_half 3
#define zox_tst_hl_count 2      // the home, the sealed room
byte zox_tst_hl_stage = 0;
int zox_tst_hl_settled = 0;
int zox_tst_hl_frames = 0;
int3 zox_tst_hl_centers[zox_tst_hl_count];  // world blocks
int zox_tst_hl_floor = 0;
entity zox_tst_hl_other = 0;    // home_light_border: the chunk generated after
// [built, loaded][home][x][y][z]: the inside's sky and blocks' light
byte zox_tst_hl_sky[2][zox_tst_hl_count][5][4][5];
byte zox_tst_hl_block[2][zox_tst_hl_count][5][4][5];

static inline TownHome zox_tst_hl_home(byte h) {
    const int3 c = zox_tst_hl_centers[h];
    return (TownHome) { { c.x, c.z }, { zox_tst_hl_half, zox_tst_hl_half }, 0, zox_tst_hl_floor, 0, home_height_of(0) };
}

static inline HomeBlocks zox_tst_hl_blocks(ecs* world, byte windows) {
    const entity realm = zox_tst_world_realm;
    const byte bricks = zox_getv(zox_tst_air_block(world, zox_id(BlockBricks)), BlockIndex);
    const entity door = zox_tst_air_block(world, zox_id(BlockDoor));
    return (HomeBlocks) { .wall = bricks, .floor = bricks, .roof = bricks,
        .glow = town_block_index(world, realm, zox_id(BlockGlowStone)), .door = zox_getv(door, BlockIndex),
        .bed = town_block_index(world, realm, zox_id(BlockBed)), .filler = town_block_index(world, realm, zox_id(BlockFiller)),
        .door_filler = block_filler_voxel(world, realm, door), .table = town_block_index(world, realm, zox_id(BlockTable)),
        .table_lamp = town_block_index(world, realm, zox_id(BlockTableLamp)),
        .window = windows ? town_block_index(world, realm, zox_id(BlockWindow)) : 0 };
}

static inline int3 zox_tst_hl_origin(ecs* world, entity chunk) {
    return int3_scale(zox_getv(chunk, ChunkPosition), octree_size(zox_getv(chunk, NodeDepth)));
}

// a home's blocks in a chunk's voxels, as a town's are made (its part in that chunk)
static inline void zox_tst_hl_build(ecs* world, entity chunk, byte h) {
    const byte depth = zox_getv(chunk, NodeDepth);
    const TownHome home = zox_tst_hl_home(h);
    const HomeBlocks blocks = zox_tst_hl_blocks(world, !h);
    Building building;
    int3 glow;
    build_home(&building, &home, &blocks, &glow);
    spinlock* lock = zox_octree_lock(world, chunk);
    zox_octree_lock_begin(lock);
    build_in_chunk(zox_getm(chunk, VoxelNode), zox_getm(chunk, BlockDatas), depth, zox_tst_hl_origin(world, chunk), 1,
        octree_size(depth), &building);
    zox_octree_lock_end(lock);
}

// a home's inside, x and z -2 to 2 from its middle, y up from its floor's air
static inline void zox_tst_hl_read(ecs* world, byte s) {
    for (byte h = 0; h < zox_tst_hl_count; h++)
    for (int x = 0; x < 5; x++) for (int y = 0; y < 4; y++) for (int z = 0; z < 5; z++) {
        const int3 c = zox_tst_hl_centers[h];
        const int3 p = { c.x + x - 2, zox_tst_hl_floor + 2 + y, c.z + z - 2 };
        zox_tst_hl_sky[s][h][x][y][z] = zox_tst_light_at(world, zox_tst_world_terrain, p, zox_light_sky);
        zox_tst_hl_block[s][h][x][y][z] = zox_tst_light_at(world, zox_tst_world_terrain, p, zox_light_block);
    }
}

static inline char* zox_tst_hl_path(ecs* world, entity chunk) {
    char filename[128];
    get_chunk_filename(filename, zox_getv(chunk, ChunkPosition));
    return join_path(zox_get(zox_tst_world_realm, FolderPath)->value, filename);
}

// its voxels emptied and loaded from its file, its lights wiped, its light stage: as chunk3_load_system
static inline byte zox_tst_hl_reload(ecs* world, entity chunk) {
    spinlock* lock = zox_octree_lock(world, chunk);
    zox_octree_lock_begin(lock);
    VoxelNode* voxels = zox_getm(chunk, VoxelNode);
    collapse_VoxelNode(voxels);
    voxels->value = 0;
    const byte loaded = load_chunk(world, zox_tst_world_realm, zox_getv(chunk, ChunkPosition), voxels,
        zox_getm(chunk, BlockDatas), zox_getm(chunk, ActiveOctree));
    zox_octree_lock_end(lock);
    chunk_lights_clear(world, chunk);
    zox_add(chunk, Loaded);
    zox_tst_chunk_light_stage(world, chunk);
    zox_add(chunk, VoxelNodeDirty);
    return loaded;
}

// its light stage done and its lights settled
static inline byte zox_tst_hl_lit(ecs* world, entity chunk) {
    if (!zox_tst_chunk_light_stage_done(world, chunk)) {
        zox_tst_hl_settled = 0;
        return 0;
    }
    return zox_tst_room_settled(world, chunk, &zox_tst_hl_settled);
}

byte zox_tst_home_light_ready(ecs* world) {
    const entity chunk = zox_tst_air_chunk(world);
    if (!chunk) {
        return 0;
    }
    zox_tst_hl_frames++;
    zox_tst_progress(zox_tst_hl_stage * 1000 + zox_tst_hl_settled);
    if (zox_tst_hl_stage == 0) {
        char* path = zox_tst_hl_path(world, chunk);
        remove(path);
        free(path);
        const int3 origin = zox_tst_hl_origin(world, chunk);
        zox_tst_hl_floor = origin.y + 1;
        zox_tst_hl_centers[0] = (int3) { origin.x + 4, 0, origin.z + 7 };
        zox_tst_hl_centers[1] = (int3) { origin.x + 11, 0, origin.z + 7 };
        for (byte h = 0; h < zox_tst_hl_count; h++) {
            zox_tst_hl_build(world, chunk, h);
        }
        zox_tst_chunk_light_stage(world, chunk);
        zox_tst_hl_stage = 1;
        return 0;
    }
    if (zox_tst_hl_stage == 1 || zox_tst_hl_stage == 3) {
        zox_tst_waiting = zox_tst_hl_stage == 1 ? "the homes' light stage and lights settled" : "the loaded homes' light";
        if (!zox_tst_hl_lit(world, chunk)) {
            return 0;
        }
        zox_tst_hl_read(world, zox_tst_hl_stage == 3);
        if (zox_tst_hl_stage == 3) {
            zox_tst_hl_stage = 4;
            return 1;
        }
        zox_add(chunk, SaveDirty);
        zox_tst_hl_frames = 0;
        zox_tst_hl_stage = 2;
        return 0;
    }
    zox_tst_waiting = "the chunk saved";
    char* path = zox_tst_hl_path(world, chunk);
    const byte saved = file_exists(path);
    free(path);
    if (!saved) {
        return zox_tst_hl_frames > 600;
    }
    zox_tst_check(zox_tst_hl_reload(world, chunk), "the chunk didn't load from its file");
    zox_tst_hl_settled = 0;
    zox_tst_hl_stage = 3;
    return 0;
}

// a home's brightest sky and blocks' light inside, and how many voxels differ from as built
static inline void zox_tst_hl_compare(byte s, byte h, int* sky, int* block, int* differ) {
    *sky = *block = *differ = 0;
    for (int x = 0; x < 5; x++) for (int y = 0; y < 4; y++) for (int z = 0; z < 5; z++) {
        const byte a = zox_tst_hl_sky[s][h][x][y][z], b = zox_tst_hl_block[s][h][x][y][z];
        *sky = a > *sky ? a : *sky;
        *block = b > *block ? b : *block;
        *differ += a != zox_tst_hl_sky[0][h][x][y][z] || b != zox_tst_hl_block[0][h][x][y][z];
    }
}

void zox_tst_home_light_check(ecs* world) {
    (void) world;
    zox_tst_check(zox_tst_hl_stage == 4, "never got to the end, at stage [%i]", zox_tst_hl_stage);
    const char* states[2] = { "built", "loaded" };
    const char* homes[zox_tst_hl_count] = { "home", "sealed room" };
    const int window_most = sunlight - 2 * light_sky_decay;
    for (byte s = 0; s < 2; s++) {
        for (byte h = 0; h < zox_tst_hl_count; h++) {
            int sky, block, differ;
            zox_tst_hl_compare(s, h, &sky, &block, &differ);
            zox_log("[tst] [metric] home_light %s %s: inside sky brightest [%i], blocks' [%i], [%i] of 100 unlike as built",
                states[s], homes[h], sky, block, differ);
            zox_tst_check(sky <= (h ? darklight : window_most), "%s %s: its sky light inside [%i], over [%i]", states[s],
                homes[h], sky, h ? darklight : window_most);
            zox_tst_check(!differ, "%s %s: [%i] voxels' light unlike as built", states[s], homes[h], differ);
        }
        // the home's sky light by its -x window (eye height, its middle) and in the far corner, its floor up
        zox_log("[tst] [metric] home_light %s: sky beside its window [%i], a step in [%i], the far corner [%i %i %i %i]",
            states[s], zox_tst_hl_sky[s][0][0][1][2], zox_tst_hl_sky[s][0][1][1][2], zox_tst_hl_sky[s][0][4][0][4],
            zox_tst_hl_sky[s][0][4][1][4], zox_tst_hl_sky[s][0][4][2][4], zox_tst_hl_sky[s][0][4][3][4]);
    }
}

byte zox_tst_home_light_border_ready(ecs* world) {
    // the fixture's wait sees the other generating: its chunk once found
    const entity chunk = zox_tst_hl_stage ? zox_tst_air_found : zox_tst_air_chunk(world);
    if (!chunk) {
        return 0;
    }
    zox_tst_progress(zox_tst_hl_stage * 1000 + zox_tst_hl_settled);
    if (zox_tst_hl_stage == 0) {
        const int3 origin = zox_tst_hl_origin(world, chunk);
        const int3 next = int3_add(zox_getv(chunk, ChunkPosition), (int3) { 1, 0, 0 });
        zox_tst_hl_other = int3_hashmap_get(zox_get(zox_tst_world_terrain, ChunkLinks)->value, next);
        zox_tst_check(zox_valid(zox_tst_hl_other), "no chunk at the air chunk's +x");
        if (!zox_valid(zox_tst_hl_other)) {
            return 1;
        }
        // the other still generating: at its towns stage, held there
        zox_set_enabled(town_walls_system, 0);
        zox_remove(zox_tst_hl_other, Generating);
        zox_remove(zox_tst_hl_other, Loaded);   // its voxel steps this time (air_chunk.c spawns it as loaded)
        const entity done[] = { zox_id(GenerateLandfill), zox_id(GenerateCaves), zox_id(GenerateVegetation) };
        zox_tst_generate_from(world, zox_tst_hl_other, done, 3);
        zox_tst_hl_floor = origin.y + 1;
        zox_tst_hl_centers[1] = (int3) { origin.x + 15, 0, origin.z + 7 };
        zox_tst_hl_build(world, chunk, 1);
        zox_tst_chunk_light_stage(world, chunk);
        zox_tst_hl_stage = 1;
        return 0;
    }
    if (zox_tst_hl_stage == 1) {
        zox_tst_waiting = "the first half lit";
        if (!zox_tst_hl_lit(world, chunk)) {
            return 0;
        }
        zox_tst_hl_build(world, zox_tst_hl_other, 1);
        generate_step_end(world, zox_tst_hl_other, zox_id(GenerateTowns), zox_getm(zox_tst_hl_other, GenerateCounter));   // its towns step built here
        zox_set_enabled(town_walls_system, 1);
        zox_tst_hl_stage = 2;
        return 0;
    }
    zox_tst_waiting = "the second half lit";
    if (!zox_tst_hl_lit(world, zox_tst_hl_other) || !zox_tst_hl_lit(world, chunk)) {
        return 0;
    }
    zox_tst_hl_read(world, 0);
    zox_tst_hl_stage = 3;
    return 1;
}

void zox_tst_home_light_border_check(ecs* world) {
    (void) world;
    zox_tst_check(zox_tst_hl_stage == 3, "never got to the end, at stage [%i]", zox_tst_hl_stage);
    int halves[2] = { 0, 0 }, lit[2] = { 0, 0 };
    for (int x = 0; x < 5; x++) for (int y = 0; y < 4; y++) for (int z = 0; z < 5; z++) {
        const byte other = x >= 3;  // the air chunk ends at its middle's x
        const byte sky = zox_tst_hl_sky[0][1][x][y][z];
        halves[other] = sky > halves[other] ? sky : halves[other];
        lit[other] += sky > darklight;
    }
    zox_log("[tst] [metric] home_light_border sky inside: first half brightest [%i] ([%i] lit), second [%i] ([%i] lit)",
        halves[0], lit[0], halves[1], lit[1]);
    for (byte k = 0; k < 2; k++) {
        zox_tst_check(halves[k] <= darklight, "the sealed room's %s half is lit by the sky [%i], [%i] voxels",
            k ? "second" : "first", halves[k], lit[k]);
    }
}
