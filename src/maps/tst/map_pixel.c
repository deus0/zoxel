// tst: map_pixel, a map moves per texel, keeps its land aligned, and redraws when a chunk changes
//  - four manual tunks and one map view; no generated world, player spawn, streaming or wall-clock waits
//  - a third of a block keeps the same texel; one block east shifts every texel by one
//  - VoxelNodeDirty clears the tunk's colours and advances the terrain's map version, redrawn by the real system
//  - run: bash bsh/tst.sh map_pixel
#define zox_tst_mp_depth 2
#define zox_tst_mp_side (1 << zox_tst_mp_depth)
#define zox_tst_mp_texels (zox_tst_mp_side * zox_tst_mp_side)

static byte zox_tst_mp_stage = 0;
static entity zox_tst_mp_terrain = 0;
static entity zox_tst_mp_character = 0;
static entity zox_tst_mp_view = 0;
static color zox_tst_mp_before[zox_tst_mp_texels];
static int2 zox_tst_mp_drawn = { 0 };
static byte zox_tst_mp_still = 0;
static byte zox_tst_mp_moved = 0;
static byte zox_tst_mp_cleared = 0;
static byte zox_tst_mp_redrawn = 0;
static int zox_tst_mp_compared = 0;
static int zox_tst_mp_mismatched = 0;

static void zox_tst_mp_tunk(ecs* world, entity terrain, int2 position) {
    const entity tunk = zox_new();
    zox_set_parent(world, tunk, terrain);
    zox_add(tunk, Chunk3Stack);
    zox_add(tunk, TunkMapColors);
    TunkMapColors* colors = zox_getm(tunk, TunkMapColors);
    resize_TunkMapColors(colors, zox_tst_mp_texels);
    for (int z = 0; z < zox_tst_mp_side; z++) {
        for (int x = 0; x < zox_tst_mp_side; x++) {
            const int gx = position.x * zox_tst_mp_side + x;
            const int gz = position.y * zox_tst_mp_side + z;
            colors->value[x + z * zox_tst_mp_side] = (color) {
                32 + (gx + 4) * 16,
                32 + (gz + 4) * 16,
                96,
                255
            };
        }
    }
    int2_hashmap_add(zox_getm(terrain, TunkLinks)->value, position, tunk);
}

// the land: a terrain of four hand filled tunks round the origin (8 x 8 blocks), a player and its character on it
static entity zox_tst_mp_land(ecs* world) {
    zox_tst_mp_terrain = zox_new();
    zox_setv(zox_tst_mp_terrain, NodeDepth, zox_tst_mp_depth);
    zox_setv(zox_tst_mp_terrain, BlockScale, 1);
    zox_setv(zox_tst_mp_terrain, TunkMapsVersion, 1);
    TunkLinks links = { .value = create_int2_hashmap(32) };
    zox_set_ptr(zox_tst_mp_terrain, TunkLinks, links);
    dispose_TunkLinks(&links);
    for (int z = -1; z <= 0; z++) {
        for (int x = -1; x <= 0; x++) {
            zox_tst_mp_tunk(world, zox_tst_mp_terrain, (int2) { x, z });
        }
    }
    const entity player = zox_new();
    zox_tst_mp_character = zox_new();
    zox_setv(zox_tst_mp_character, Position3D, ((float3) { 0.5f, 90, 0.5f }));
    zox_setv(zox_tst_mp_character, Rotation3D, quaternion_identity);   // a map arrow turns as it faces
    zox_set_link(world, player, CharacterLink, zox_tst_mp_character);
    return player;
}

static void zox_tst_mp_spawn(ecs* world) {
    const entity player = zox_tst_mp_land(world);
    const entity map = zox_new();
    zox_set_link(world, map, TerrainLink, zox_tst_mp_terrain);
    zox_set_link(world, map, PlayerLink, player);
    zox_setv(map, MapZoom, 0);
    const entity body = zox_new();
    zox_set_parent(world, body, map);
    zox_tst_mp_view = zox_new();
    zox_set_parent(world, zox_tst_mp_view, body);
    zox_add(zox_tst_mp_view, MapView);
    zox_setv(zox_tst_mp_view, MapBlocksPerTexel, 1);
    zox_setv(zox_tst_mp_view, MapDrawnAt, int2_hidden);
    zox_setv(zox_tst_mp_view, MapDrawnVersion, -1);
    zox_setv(zox_tst_mp_view, MapDrawnWhole, 0);
    zox_setv(zox_tst_mp_view, MapDrawnTime, 0);
    zox_setv(zox_tst_mp_view, TextureSize, int2_zero);
    zox_setv(zox_tst_mp_view, TextureData, 0);
}

static void zox_tst_mp_move(ecs* world, float x) {
    zox_setv(zox_tst_mp_character, Position3D, ((float3) { x, 90, 0.5f }));
}

byte zox_tst_map_pixel_ready(ecs* world) {
    zox_tst_progress(zox_tst_mp_stage);
    if (zox_tst_mp_stage == 0) {
        zox_tst_mp_spawn(world);
        zox_tst_mp_stage = 1;
        return 0;
    }
    const entity terrain = zox_tst_mp_terrain;
    const entity view = zox_tst_mp_view;
    const int version = zox_getv(terrain, TunkMapsVersion);
    if (zox_tst_mp_stage == 1) {
        zox_tst_waiting = "the manual map fixture to draw";
        if (zox_getv(view, MapDrawnVersion) != version || !zox_getv(view, MapDrawnWhole)) {
            return 0;
        }
        const TextureData* data = zox_get(view, TextureData);
        zox_tst_check(zox_getv(view, TextureSize).x == zox_tst_mp_side && data->length == zox_tst_mp_texels,
            "the manual map has the wrong texture size");
        if (data->length != zox_tst_mp_texels) {
            return 1;
        }
        memcpy(zox_tst_mp_before, data->value, sizeof(zox_tst_mp_before));
        zox_tst_mp_drawn = zox_getv(view, MapDrawnAt);
        zox_tst_mp_move(world, 0.5f + 1.0f / 3.0f);
        zox_tst_mp_stage = 2;
        return 0;
    }
    if (zox_tst_mp_stage == 2) {
        const TextureData* data = zox_get(view, TextureData);
        zox_tst_mp_still = int2_equals(zox_getv(view, MapDrawnAt), zox_tst_mp_drawn) &&
            zox_getv(view, MapDrawnVersion) == version && !memcmp(zox_tst_mp_before, data->value, sizeof(zox_tst_mp_before));
        zox_tst_mp_move(world, 1.5f);
        zox_tst_mp_stage = 3;
        return 0;
    }
    if (zox_tst_mp_stage == 3) {
        const int2 drawn = zox_getv(view, MapDrawnAt);
        zox_tst_mp_moved = drawn.x == zox_tst_mp_drawn.x + 1 && drawn.y == zox_tst_mp_drawn.y;
        const TextureData* data = zox_get(view, TextureData);
        const int step = zox_maps_flip_x ? -1 : 1;
        for (int y = 0; y < zox_tst_mp_side; y++) {
            for (int x = 0; x < zox_tst_mp_side; x++) {
                const int before_x = x + step;
                if (before_x < 0 || before_x >= zox_tst_mp_side) {
                    continue;
                }
                const color now = data->value[x + y * zox_tst_mp_side];
                const color before = zox_tst_mp_before[before_x + y * zox_tst_mp_side];
                zox_tst_mp_compared++;
                zox_tst_mp_mismatched += now.r != before.r || now.g != before.g || now.b != before.b;
            }
        }
        const entity chunk = zox_new();
        zox_set_parent(world, chunk, terrain);
        zox_setv(chunk, ChunkPosition, int3_zero);
        zox_add(chunk, VoxelNodeDirty);
        zox_tst_mp_stage = 4;
        return 0;
    }
    zox_tst_waiting = "the chunk change to invalidate and redraw the manual map";
    if (version > 1) {
        const entity tunk = int2_hashmap_get(zox_get(terrain, TunkLinks)->value, int2_zero);
        zox_tst_mp_cleared |= zox_valid(tunk) && zox_get(tunk, TunkMapColors)->length == 0;
    }
    zox_tst_mp_redrawn |= zox_getv(view, MapDrawnVersion) == version && version > 1;
    return zox_tst_mp_cleared && zox_tst_mp_redrawn;
}

void zox_tst_map_pixel_check(ecs* world) {
    (void) world;
    zox_log("[tst] [metric] map_pixel [%i] texels, [%i] of [%i] shifted wrong", zox_tst_mp_texels, zox_tst_mp_mismatched,
        zox_tst_mp_compared);
    zox_tst_check(zox_tst_mp_still, "moving a third of a block redrew the minimap");
    zox_tst_check(zox_tst_mp_moved, "moving a block east didn't redraw the minimap a texel over");
    zox_tst_check(zox_tst_mp_compared == 12, "only [%i] texels to compare", zox_tst_mp_compared);
    zox_tst_check(!zox_tst_mp_mismatched, "[%i] of [%i] texels aren't their neighbour's from before", zox_tst_mp_mismatched,
        zox_tst_mp_compared);
    zox_tst_check(zox_tst_mp_cleared, "a chunk changing didn't clear its tunk's map colours");
    zox_tst_check(zox_tst_mp_redrawn, "the minimap didn't redraw after a tunk's colours changed");
}

void zox_tsts_map_pixel(ecs* world) {
    (void) world;
    zox_tst_add("map_pixel", zox_tst_map_pixel_ready, zox_tst_map_pixel_check, 30);
    zox_tst_set_setup("map_pixel", NULL, 1);
}
