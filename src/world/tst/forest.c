// The trees of a world to look at and to time (tool view_forest, bsh/tools/view_forest.sh): the wood nearest the player, the
//  camera freed in it, day time
//  - ground.bmp, above.bmp, close.bmp (under one of its trees, looking up), town.bmp (one by the nearest town's edge, the town
//    behind it)
//  - then standing in it and walking through it, 10 seconds each: frames, draws, vertices and memory logged
//  - zox_tst_block_trees=1: with trees of whole blocks, the same land to compare
#define zox_tst_forest_shots 4
#define zox_tst_forest_seconds 10
#define zox_tst_forest_speed 6.0f       // blocks a second
static const char* zox_tst_forest_names[] = { "ground", "above", "close", "town" };
static struct {
    byte stage;
    int settled;
    byte picked;        // this shot's tree found, the land round it loaded
    int2 wood, town;
    float3 tree;
    double start;
    zox_tst_frames frames;
} zox_tst_forest;

static void zox_tst_forest_setup() {
    const char* blocks = getenv("zox_tst_block_trees");
    if (blocks && blocks[0] == '1') {
        zoxel_tree_variants = 0;
    }
    zox_tst_forest.start = get_time_ms();
}

// how thick the trees grow round a column: its biomes' chances, the loaded columns' within 3
static float zox_tst_forest_chance(ecs* world, const BiomeLinks* biomes, int2 at) {
    float chance = 0;
    zox_each_begin(BiomeMap);
        if (!zox_has(e, TunkPosition) || !zox_has(e, TunkLod)) {
            continue;
        }
        const int2 there = int2_scale1(zox_getv(e, TunkPosition), 16);
        const byte lod = zox_getv(e, TunkLod), middle = octree_size(lod) / 2;
        const byte biome = getv_BiomeMap(zox_get(e, BiomeMap), lod, (byte2) { middle, middle });
        if (biome < biomes->length && int2_distance(there, at) < 48) {
            chance += zox_getv(biomes->value[biome], TreeChance) / 28;
        }
    zox_each_end();
    return chance;
}

// the loaded column with the most trees a biome grows, the nearest of them, out of towns; the nearest town's edge
static void zox_tst_forest_find(ecs* world, entity terrain, int2 player) {
    const BiomeLinks* biomes = zox_get(zox_get_parent(world, terrain), BiomeLinks);
    const int length = octree_size(zox_getv(terrain, NodeDepth));
    float best = -1;
    zox_each_begin(BiomeMap);
        if (!zox_has(e, TunkPosition) || !zox_has(e, TunkLod)) {
            continue;
        }
        const byte lod = zox_getv(e, TunkLod), middle = octree_size(lod) / 2;
        const byte biome = getv_BiomeMap(zox_get(e, BiomeMap), lod, (byte2) { middle, middle });
        const int2 at = int2_add(int2_scale1(zox_getv(e, TunkPosition), length), int2_single(length / 2));
        const float distance = int2_distance(at, player);
        byte in_town = 0;
        zox_each_begin(Town);
            in_town |= int2_distance(zox_getv(e, BlockPosition2), at) < zox_getv(e, TownSize).x / 2 + 2 * length;
        zox_each_end();
        if (biome >= biomes->length || in_town) {
            continue;
        }
        const float score = zox_tst_forest_chance(world, biomes, at) * 1000 - distance;
        if (score > best) {
            best = score;
            zox_tst_forest.wood = at;
        }
    zox_each_end();
    float nearest = 1e9f;
    zox_each_begin(Town);
        const int2 at = zox_getv(e, BlockPosition2);
        if (int2_distance(at, player) < nearest) {
            nearest = int2_distance(at, player);
            zox_tst_forest.town = at;
        }
    zox_each_end();
    zox_log("[tst] the wood is at [%i %i], score [%.1f], a town at [%i %i]", zox_tst_forest.wood.x, zox_tst_forest.wood.y, best,
        zox_tst_forest.town.x, zox_tst_forest.town.y);
}

// the tree nearest a column (its base), of blocks or not; the column with none loaded
static float3 zox_tst_forest_tree(ecs* world, entity terrain, int2 to) {
    const float scale = zox_getv(terrain, BlockScale);
    float3 best = zox_tst_aesthetic_at(world, terrain, to, 0, scale);
    float nearest = 1e9f;
    zox_each_begin(BlockTree);
        if (!zox_is_linked_any(world, e, ChunkLink)) {
            continue;   // a block, not one in the world
        }
        const float3 p = zox_getv(e, Position3D);
        const float distance = int2_distance((int2) { (int) (p.x / scale), (int) (p.z / scale) }, to);
        if (distance < nearest) {
            nearest = distance;
            best = p;
            best.y -= zox_getv(e, Bounds3D).y;
        }
    zox_each_end();
    return best;
}

static byte zox_tst_forest_frames(ecs* world, const char* name) {
    if (!zox_tst_forest.start) {
        zox_tst_forest.start = get_time_ms();
        zox_tst_frames_begin(world, &zox_tst_forest.frames);
        __atomic_exchange_n(&zox_gpu_draws, 0, __ATOMIC_RELAXED);
        __atomic_exchange_n(&zox_gpu_draw_indices, 0, __ATOMIC_RELAXED);
        return 0;
    }
    zox_tst_frames_tick(world, &zox_tst_forest.frames);
    if (get_time_ms() - zox_tst_forest.start < zox_tst_forest_seconds * 1000) {
        return 0;
    }
    const int count = zox_tst_forest.frames.count;
    double slowest = 0, all = 0;
    for (int i = 0; i < count; i++) {
        slowest = fmax(slowest, zox_tst_forest.frames.times[i]);
        all += zox_tst_forest.frames.times[i];
    }
    zox_log("[tst] [metric] forest %s: fps [%.0f] lowest low [%.0f], a frame [%lu] draws [%lu] triangles, memory [%.0f] MB",
        name, count * 1000 / all, 1000 / slowest, __atomic_exchange_n(&zox_gpu_draws, 0, __ATOMIC_RELAXED) / count,
        __atomic_exchange_n(&zox_gpu_draw_indices, 0, __ATOMIC_RELAXED) / count / 3, zox_profile_memory_mb());
    zox_tst_frames_log(world, &zox_tst_forest.frames, name);
    zox_tst_frames_dispose(&zox_tst_forest.frames);
    zox_tst_forest.start = 0;
    return 1;
}

byte zox_tst_view_forest_ready(ecs* world) {
    if (!zox_tst_player_spawn_ready(world)) {
        return 0;
    }
    const entity character = zox_tst_player_character(world), terrain = zox_get_link(world, character, TerrainLink);
    const float scale = zox_getv(terrain, BlockScale);
    if (zox_tst_forest.stage == 0) {
        zox_log("[tst] [metric] forest load: [%.1f] s till the player stands in its world", (get_time_ms() - zox_tst_forest.start) / 1000);
        zox_tst_forest.start = 0;
        const float3 p = zox_getv(character, Position3D);
        zox_tst_forest_find(world, terrain, (int2) { p.x / scale, p.z / scale });
        zox_tst_forest.stage = 1;
        return 0;
    }
    zox_tst_waiting = "the wood's picture";
    if (zox_screenshot_request[0]) {
        return 0;
    }
    const byte shot = zox_tst_forest.stage - 1;
    const int2 wood = zox_tst_forest.wood;
    float3 eye, target;
    if (shot >= zox_tst_forest_shots) {
        // 60 blocks through the wood, standing at its start first
        const byte walks = shot > zox_tst_forest_shots;
        const float along = walks && zox_tst_forest.start ?
            (get_time_ms() - zox_tst_forest.start) / 1000 * zox_tst_forest_speed : 0;
        TerrainHeights heights;
        terrain_heights_begin(world, terrain, &heights);
        const float x = wood.x - 30 + along;
        const float a = terrain_height_at(&heights, (int2) { (int) floorf(x), wood.y });
        const float b = terrain_height_at(&heights, (int2) { (int) floorf(x) + 1, wood.y });
        eye = float3_scale((float3) { x, a + (b - a) * (x - floorf(x)) + 4, wood.y + 0.5f }, scale);
        target = float3_add(eye, (float3) { 10, 0, 0 });
    } else {
        // over the land first, its tree picked once that's loaded
        const int2 to = shot == 3 ? (int2) { zox_tst_forest.town.x, zox_tst_forest.town.y - 60 } : wood;
        const float3 tree = zox_tst_forest.picked ? zox_tst_forest.tree : zox_tst_forest_tree(world, terrain, to);
        const float3 off[] = { { -9, 3, -5 }, { -20, 22, -20 }, { -2.5f, 1.5f, -2 }, { -4, 4, -14 } };
        const float3 way[] = { { 0, 4, 0 }, { 0, 0, 0 }, { 0, 8, 0 }, { 3, 4, 0 } };
        zox_tst_forest.tree = tree;
        eye = float3_add(tree, float3_scale(off[shot], scale));
        target = float3_add(tree, float3_scale(way[shot], scale));
    }
    // the player out of the way, over the camera's columns
    zox_setv(character, Position3D, float3_add(eye, (float3) { 0, shot >= zox_tst_forest_shots ? 0 : 30, 0 }));
    zox_setv(character, Velocity3D, float3_zero);
    const entity camera = zox_tst_aesthetic_camera(world, eye, target);
    if (zox_tst_forest.settled < zox_tst_aesthetic_settle_frames * 12) {
        const byte busy = !camera || zox_tst_stream_dirty(world, camera) || zox_tst_terrain_busy(world, local_terrain);
        zox_tst_forest.settled = busy ? 0 : zox_tst_forest.settled + 1;
        zox_tst_progress(zox_tst_forest.stage * 1000 + zox_tst_forest.settled);
        return 0;
    }
    if (shot < zox_tst_forest_shots && !zox_tst_forest.picked) {
        zox_tst_forest.picked = 1;
        zox_tst_forest.settled = 0;
        zox_log("[tst] [%s] looks at the tree at [%.0f %.0f %.0f]", zox_tst_forest_names[shot], zox_tst_forest.tree.x / scale,
            zox_tst_forest.tree.y / scale, zox_tst_forest.tree.z / scale);
        return 0;
    }
    if (shot >= zox_tst_forest_shots) {
        zox_tst_progress(zox_tst_forest.stage * 100000 + zox_tst_forest.frames.count);
        if (!zox_tst_forest_frames(world, shot == zox_tst_forest_shots ? "standing" : "walking")) {
            return 0;
        }
        zox_tst_forest.stage++;
        return shot > zox_tst_forest_shots;
    }
    char name[64];
    snprintf(name, sizeof(name), "%s.bmp", zox_tst_forest_names[shot]);
    snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path(name));
    zox_tst_forest.stage++;
    zox_tst_forest.picked = 0;
    zox_tst_forest.settled = 0;
    return 0;
}

void zox_tst_view_forest_check(ecs* world) {
    (void) world;
}

void zox_tsts_zoxel_forest(ecs* world) {
    (void) world;
    zox_tst_add("view_forest", zox_tst_view_forest_ready, zox_tst_view_forest_check, 300);
    zox_tst_set_setup("view_forest", zox_tst_forest_setup, 0);
    zox_tst_set_tool("view_forest");    // bsh/tools/view_forest.sh
}
