// Town fixtures: a world of its own (world_only.c), regions and tunks by hand, no player or streaming
// the four regions round the origin (done generating, highways need their neighbours), the origin's returned
static entity zox_tst_town_regions(ecs* world, entity terrain) {
    const int length = octree_size(zox_getv(terrain, NodeDepth));
    entity region = 0;
    for (int x = -1; x <= 0; x++) for (int y = -1; y <= 0; y++) {
        const int2 region_position = { x, y };
        const entity current = spawn_region(world, prefab_region, terrain, 666 + x * 31 + y, region_position,
            int2_one, int2_scale1(region_position, length * region_dividor), int2_single(length * region_dividor));
        int2_hashmap_add(zox_getm(terrain, RegionLinks)->value, region_position, current);
        if (!x && !y) {
            region = current;
        }
    }
    return region;
}

// a full detail tunk in a region, its maps flat at a height, at its towns step (town_map_system)
static entity zox_tst_town_tunk(ecs* world, entity terrain, entity region, int2 position, byte height) {
    const byte depth = zox_getv(terrain, NodeDepth);
    const int length = octree_size(depth);
    const entity tunk = spawn_tunk(world, prefab_tunk2, terrain, region, position, 0, depth);
    HeightMap* heights = zox_getm(tunk, HeightMap);
    BiomeMap* biomes = zox_getm(tunk, BiomeMap);
    TownMap* towns = zox_getm(tunk, TownMap);
    VegetationMap* vegetation = zox_getm(tunk, VegetationMap);
    byte grid[length * length];
    memset(grid, 0, sizeof(grid));
    from_array_BiomeMap(biomes, depth, grid);
    from_array_TownMap(towns, depth, grid);
    from_array_VegetationMap(vegetation, depth, grid);
    memset(grid, height, sizeof(grid));
    from_array_HeightMap(heights, depth, grid);
    const entity done[] = { zox_id(GenerateBiomes), zox_id(GenerateHeights), zox_id(GenerateVegetation), zox_id(GenerateMountains) };
    zox_tst_generate_from(world, tunk, done, 4);
    return tunk;
}

// tst: town_fixture_maps, towns draw into every tunk they cross, walls join up across tunk edges
//  - a town of its own (homes and roads by their systems) crossing a 5x5 of full detail tunks at their towns step, on
//    the town fixture (no player, streaming or generated world), until every tunk's maps are drawn (a 300 frame cap)
//  - each tunk, for every town in its region, every column of the tunk inside it (not region_tunk_box, which the maps
//    use to draw)
//  - its wall's band (its curve, fun/town.c) is wall (a wall, edge, spike or the gate), every column inside it marked
//  - counts towns crossing tunks, so walls drawn by more than one tunk are checked
//  - run: bash bsh/tst.sh town_fixture_maps
#define zox_tst_town_fixture_maps_side 5
entity zox_tst_town_fixture_maps_terrain = 0;
entity zox_tst_town_fixture_maps_tunks[zox_tst_town_fixture_maps_side * zox_tst_town_fixture_maps_side];
int zox_tst_town_fixture_maps_frames = 0;

byte zox_tst_town_fixture_maps_ready(ecs* world) {
    const entity terrain = zox_tst_world_ready(world);
    if (!terrain) {
        return 0;
    }
    if (!zox_tst_town_fixture_maps_terrain) {
        zox_tst_town_fixture_maps_terrain = terrain;
        const entity region = zox_tst_town_regions(world, terrain);
        spawn_town(world, prefab_town, region, 4321, (int2) { 40, 40 }, (byte2) { 64, 64 }, 6, 6);
        for (int x = 0; x < zox_tst_town_fixture_maps_side; x++) for (int y = 0; y < zox_tst_town_fixture_maps_side; y++) {
            zox_tst_town_fixture_maps_tunks[x * zox_tst_town_fixture_maps_side + y] = zox_tst_town_tunk(world, terrain, region, (int2) { x, y }, 20);
        }
        return 0;
    }
    // every tunk drawn (its Generating removed once its town map is drawn), a 300 frame cap for the
    //  checks to say what's missing
    zox_tst_waiting = "the town to draw into its tunks";
    int generating = 0;
    for (int i = 0; i < zox_tst_town_fixture_maps_side * zox_tst_town_fixture_maps_side; i++) {
        generating += zox_has(zox_tst_town_fixture_maps_tunks[i], Generating);
    }
    zox_tst_progress(generating);
    return !generating || ++zox_tst_town_fixture_maps_frames > 300;
}

static inline byte zox_tst_town_fixture_is_wall(byte value) {
    return value == zox_town_type_wall || value == zox_town_type_wall_edge ||
        value == zox_town_type_wall_spike || value == zox_town_type_gate;
}

void zox_tst_town_fixture_maps_check(ecs* world) {
    int tunks = 0, columns = 0, ring_wrong = 0, inside_unmarked = 0;
    int grass_zones = 0, bare_zones = 0;
    // towns seen, and how many tunks each was drawn in
    entity towns_seen[256];
    int towns_tunks[256];
    int towns_count = 0;
    zox_tst_check(zox_tst_town_fixture_maps_frames <= 300, "tunks never finished drawing their towns");
    iter it2 = zox_children(world, zox_tst_town_fixture_maps_terrain);
    while (zox_children_next(it2)) {
        for (int i = 0; i < it2.count; i++) {
            const entity tunk = it2.entities[i];
            // drawn tunks (no Generating once a tunk is done, its town map is sized)
            if (!zox_has(tunk, TownMap) || !zox_has(tunk, TunkPosition) || !zox_has(tunk, TunkLod) ||
                zox_has(tunk, Generating))
            {
                continue;
            }
            RegionTunk rt;
            if (!region_tunk_begin(world, tunk, zox_getv(tunk, TunkLod), zox_getv(tunk, TunkPosition), &rt) ||
                rt.depth_difference != 1)
            {
                continue;
            }
            const TownMap* town_map = zox_get(tunk, TownMap);
            const VegetationMap* vegetation = zox_get(tunk, VegetationMap);
            if (!made_TownMap(town_map, zox_getv(tunk, TunkLod))) {
                continue;
            }
            tunks++;
            entity towns[zox_children_capacity];
            const uint towns_length = zox_get_children_by_id(world, rt.region, towns, zox_children_capacity, zox_id(Town));
            for (uint j = 0; j < towns_length; j++) {
                const TownShape shape = town_shape_of(world, towns[j]);
                const int2 center = zox_getv(towns[j], BlockPosition2);
                const byte2 size = zox_getv(towns[j], TownSize);
                const int left = center.x - size.x / 2, right = center.x + size.x / 2;
                const int bottom = center.y - size.y / 2, top = center.y + size.y / 2;
                // every column of the tunk, not region_tunk_box (the maps use it, a bug there would hide here)
                int2 position;
                byte in_tunk = 0;
                for (position.x = 0; position.x < rt.length && !in_tunk; position.x++) {
                    for (position.y = 0; position.y < rt.length && !in_tunk; position.y++) {
                        const int2 g = region_tunk_global(&rt, position);
                        in_tunk = g.x >= left && g.x <= right && g.y >= bottom && g.y <= top;
                    }
                }
                if (!in_tunk) {
                    continue;
                }
                int t = 0;
                for (; t < towns_count && towns_seen[t] != towns[j]; t++) { }
                if (t == towns_count && towns_count < 256) {
                    towns_seen[towns_count] = towns[j];
                    towns_tunks[towns_count++] = 0;
                }
                if (t < 256) {
                    towns_tunks[t]++;
                }
                for (position.x = 0; position.x < rt.length; position.x++) {
                    for (position.y = 0; position.y < rt.length; position.y++) {
                        const int2 g = region_tunk_global(&rt, position);
                        if (g.x < left || g.x > right || g.y < bottom || g.y > top) {
                            continue;
                        }
                        const byte lod = zox_getv(tunk, TunkLod);
                        const byte2 column = { position.x, position.y };
                        const byte value = getv_TownMap(town_map, lod, column);
                        if (value == zox_town_type_zone && vegetation && made_VegetationMap(vegetation, lod)) {
                            grass_zones++;
                            bare_zones += getv_VegetationMap(vegetation, lod, column) != zox_vegetation_grass;
                        }
                        const float depth = town_shape_depth(&shape, g);
                        columns++;
                        if (depth >= 0 && depth < shape.thickness) {
                            ring_wrong += !zox_tst_town_fixture_is_wall(value);
                        } else if (depth >= shape.thickness) {
                            inside_unmarked += value == zox_town_type_none;
                        }
                    }
                }
            }
        }
    }
    int crossing = 0;
    for (int t = 0; t < towns_count; t++) {
        crossing += towns_tunks[t] > 1;
    }
    zox_log("[tst] [metric] town_maps tunks [%i] towns [%i] crossing tunks [%i] columns checked [%i], grass zones [%i] bare [%i]",
        tunks, towns_count, crossing, columns, grass_zones, bare_zones);
    zox_tst_check(towns_count > 0, "no towns drawn in [%i] tunks", tunks);
    zox_tst_check(crossing > 0, "no town crosses tunks, the across tunks case isn't checked");
    zox_tst_check(!ring_wrong, "[%i] columns in a town's wall band aren't wall", ring_wrong);
    zox_tst_check(!inside_unmarked, "[%i] columns inside a town aren't marked", inside_unmarked);
    zox_tst_check(grass_zones > 0, "no open town ground checked for grass");
    zox_tst_check(!bare_zones, "[%i] of [%i] open town columns are bare dirt, not grass", bare_zones, grass_zones);
}

// tst: home_roofs, roof shapes (build_home, towns/fun/home.c): flat is flat, peaked rises a block a column in from its
//  long sides to a ridge, symmetric, gables at its ends, a turned home's ridge turns with it
//  - run: bash bsh/tst.sh home_roofs
byte zox_tst_home_roofs_ready(ecs* world) {
    (void) world;
    return 1;
}

// the highest box of a block over a column, -1 if none
static inline int zox_tst_build_top(const Building* b, int2 g, byte block) {
    int top = -1;
    for (byte i = 0; i < b->count; i++) {
        const BuildBox* box = &b->boxes[i];
        if (box->block == block && g.x >= box->min.x && g.x <= box->max.x && g.y >= box->min.z && g.y <= box->max.z) {
            top = int_max(top, box->max.y);
        }
    }
    return top;
}

static inline int zox_tst_build_at(const Building* b, int3 g) {
    int block = -1;
    for (byte i = 0; i < b->count; i++) {
        const BuildBox* box = &b->boxes[i];
        if (g.x >= box->min.x && g.x <= box->max.x && g.y >= box->min.y && g.y <= box->max.y &&
            g.z >= box->min.z && g.z <= box->max.z) {
            block = box->block;
        }
    }
    return block;
}

void zox_tst_home_roofs_check(ecs* world) {
    (void) world;
    const HomeBlocks blocks = { .wall = 1, .floor = 2, .roof = 3, .glow = 0 };
    const TownHome flat = { { 100, 100 }, { 5, 3 }, 0, 10, 0, 6 };
    const TownHome peaked = { { 100, 100 }, { 5, 3 }, 1, 10, 0, 6 };   // longer along x: its ridge runs along x
    const TownHome turned = { { 100, 100 }, { 3, 5 }, 1, 10, 1, 6 };   // facing +x, longer along z: its ridge along z
    Building b;
    int3 glow;
    const int roof = 10 + 6;
    build_home(&b, &flat, &blocks, &glow);
    int flat_rises = 0;
    for (int x = 95; x <= 105; x++) for (int y = 97; y <= 103; y++) {
        flat_rises += zox_tst_build_top(&b, (int2) { x, y }, 3) != roof;
    }
    zox_tst_check(!flat_rises, "a flat roof isn't flat at [%i] columns", flat_rises);
    build_home(&b, &peaked, &blocks, &glow);
    #define zox_tst_rise(g) (zox_tst_build_top(&b, g, 3) - roof)
    zox_tst_check(zox_tst_rise(((int2) { 100, 97 })) == 0, "a peaked roof doesn't start at its wall");
    zox_tst_check(zox_tst_rise(((int2) { 100, 100 })) == 3, "its ridge isn't 3 up, it's [%i]", zox_tst_rise(((int2) { 100, 100 })));
    int asymmetric = 0, steps = 0;
    for (int y = 97; y <= 100; y++) {
        asymmetric += zox_tst_rise(((int2) { 102, y })) != zox_tst_rise(((int2) { 102, 200 - y }));
        steps += y > 97 && zox_tst_rise(((int2) { 102, y })) != zox_tst_rise(((int2) { 102, y - 1 })) + 1;
    }
    zox_tst_check(!asymmetric && !steps, "the roof isn't a symmetric slope, [%i] uneven, [%i] steps off", asymmetric, steps);
    // gables: its ends walled up to the roof, a side isn't
    zox_tst_check(zox_tst_build_top(&b, (int2) { 95, 100 }, 1) == roof + 2 && zox_tst_build_top(&b, (int2) { 105, 100 }, 1) == roof + 2,
        "its ends aren't gables, walled to [%i]", zox_tst_build_top(&b, (int2) { 95, 100 }, 1));
    zox_tst_check(zox_tst_build_top(&b, (int2) { 100, 97 }, 1) == roof - 1, "a side is walled over its wall height");
    zox_tst_check(int3_equals(glow, (int3) { 100, roof + 3, 100 }), "its glow stone isn't at its ridge's middle");
    // turned: the same roof, its ridge along z
    build_home(&b, &turned, &blocks, &glow);
    zox_tst_check(zox_tst_rise(((int2) { 97, 100 })) == 0 && zox_tst_rise(((int2) { 100, 100 })) == 3 && zox_tst_rise(((int2) { 100, 103 })) == 3,
        "a turned home's ridge doesn't run along z");
    const int2 room = home_half_local(&turned);
    const int2 inside[] = { { 0, 0 }, { -room.x + 1, 0 }, { room.x - 1, 0 }, { 0, -room.y + 1 } };
    for (byte i = 0; i < sizeof(inside) / sizeof(inside[0]); i++) {
        const int2 offset = build_turn(turned.facing, inside[i].x, inside[i].y);
        const int3 at = { turned.center.x + offset.x, turned.floor + 2, turned.center.y + offset.y };
        zox_tst_check(zox_tst_build_at(&b, at) == 0, "a turned home leaves preexisting water in its room at [%i %i %i]",
            at.x, at.y, at.z);
    }
    #undef zox_tst_rise
}


// tst: glow_light, a glow stone lights a dark tunnel, fading with distance, and removing it darkens it again
//  - a fixed-seed chunk3 parent, no player or streaming: a solid 10 x 3 x 3 box in its middle chunk, the eight air
//    voxels inside it the sealed tunnel (local x 4 to 11); a glow stone at x 4
//  - every step waits for the fixture's edits, lighting and meshes to settle, not a time; the tunnel is dark before
//    the stone, lit and falling off with distance beside it, and dark again after its removal
//  - run: bash bsh/tst.sh glow_light
byte zox_tst_glow_stage = 0;
byte zox_tst_glow_before[8];
byte zox_tst_glow_lit[8];
byte zox_tst_glow_dark[8];

static inline void zox_tst_glow_set(ecs* world, entity chunk, byte3 position, byte value) {
    VoxelNodeQueue* queue = zox_getm(chunk, VoxelNodeQueue);
    a_VoxelNodeQueue(queue, (VoxelNodeUpdate) { .value = value, .position = position });
}

static inline void zox_tst_glow_read(ecs* world, entity chunk, byte* lights) {
    const byte depth = zox_getv(chunk, NodeDepth);
    for (byte i = 0; i < 8; i++) {
        lights[i] = chunk_light_brightest(world, chunk, depth, (byte3) { 4 + i, 8, 8 });
    }
}

byte zox_tst_glow_light_ready(ecs* world) {
    if (!zox_tst_chunk3_parent_ready(world)) {
        return 0;
    }
    zox_tst_progress(zox_tst_glow_stage);
    const entity chunk = zox_tst_chunk_at(world, (int3) { 0, 0, 0 });
    if (zox_tst_glow_stage == 0) {
        zox_tst_waiting = "a sealed tunnel in the middle chunk";
        const byte solid = zox_tst_chunks_block(world, zox_block_material_solid, 0);
        VoxelNodeQueue* queue = zox_getm(chunk, VoxelNodeQueue);
        for (byte x = 3; x <= 12; x++) for (byte y = 7; y <= 9; y++) for (byte z = 7; z <= 9; z++) {
            if (x == 3 || x == 12 || y == 7 || y == 9 || z == 7 || z == 9) {
                a_VoxelNodeQueue(queue, (VoxelNodeUpdate) { .value = solid, .position = (byte3) { x, y, z } });
            }
        }
        zox_tst_glow_stage = 1;
        return 0;
    }
    if (zox_tst_glow_stage == 1) {
        zox_tst_glow_read(world, chunk, zox_tst_glow_before);
        const entity glow = zox_get_child_by_id(world, zox_tst_chunks_realm, zox_id(BlockGlowStone));
        zox_tst_glow_set(world, chunk, (byte3) { 4, 8, 8 }, zox_getv(glow, BlockIndex));
        zox_tst_glow_stage = 2;
        return 0;
    }
    if (zox_tst_glow_stage == 2) {
        zox_tst_glow_read(world, chunk, zox_tst_glow_lit);
        zox_tst_glow_set(world, chunk, (byte3) { 4, 8, 8 }, 0);
        zox_tst_glow_stage = 3;
        return 0;
    }
    zox_tst_glow_read(world, chunk, zox_tst_glow_dark);
    zox_tst_glow_stage = 4;
    return 1;
}

void zox_tst_glow_light_check(ecs* world) {
    (void) world;
    zox_tst_check(zox_tst_glow_stage == 4, "the light test stopped at stage [%i]", zox_tst_glow_stage);
    if (zox_tst_glow_stage != 4) {
        return;
    }
    int initially_lit = 0;
    for (int i = 0; i < 8; i++) {
        initially_lit += zox_tst_glow_before[i] > darklight + 4;
    }
    zox_tst_check(!initially_lit, "[%i] sealed tunnel voxels were lit before the glow stone", initially_lit);
    zox_log("[tst] lit [%i %i %i %i %i %i %i] dark [%i %i %i %i %i %i %i]",
        zox_tst_glow_lit[1], zox_tst_glow_lit[2], zox_tst_glow_lit[3], zox_tst_glow_lit[4], zox_tst_glow_lit[5], zox_tst_glow_lit[6], zox_tst_glow_lit[7],
        zox_tst_glow_dark[1], zox_tst_glow_dark[2], zox_tst_glow_dark[3], zox_tst_glow_dark[4], zox_tst_glow_dark[5], zox_tst_glow_dark[6], zox_tst_glow_dark[7]);
    // 0 was the glow stone, 1 beside it
    zox_tst_check(zox_tst_glow_lit[1] > darklight + 100, "beside the glow stone is [%i]", zox_tst_glow_lit[1]);
    int rising = 0;
    for (int i = 2; i < 8; i++) {
        rising += zox_tst_glow_lit[i] > zox_tst_glow_lit[i - 1];
    }
    zox_tst_check(!rising, "the light doesn't fade along the tunnel ([%i] rises)", rising);
    int lit_after = 0;
    for (int i = 0; i < 8; i++) {
        lit_after += zox_tst_glow_dark[i] > darklight + 4;
    }
    zox_tst_check(!lit_after, "[%i] tunnel voxels still lit after the glow stone was removed", lit_after);
}

// a realm's block with a tag, its voxel value, 0 if none
static inline int zox_tst_block_id(ecs* world, entity realm, entity tag) {
    const entity block = zox_get_child_by_id(world, realm, tag);
    return zox_valid(block) ? zox_getv(block, BlockIndex) : 0;
}

static inline entity zox_tst_block_at(ecs* world, entity realm, byte id) {
    const BlockLinks* blocks = zox_get(realm, BlockLinks);
    for (int i = 0; blocks && i < blocks->length; i++) {
        if (zox_getv(blocks->value[i], BlockIndex) == id) {
            return blocks->value[i];
        }
    }
    return 0;
}

static inline const char* zox_tst_block_name(ecs* world, entity realm, byte id) {
    const entity block = zox_tst_block_at(world, realm, id);
    return block ? zox_getn(block) : "unknown";
}

// tst: town_fixture_homes, homes are placed inside their towns, apart from each other, a few a town, of 3 types or more (home_types)
//  - off their town's square, a road from each door, its gate on its wall (towns/fun/town.c)
//  - its roads go round its homes: no road's middle line crosses a home (they cut through them before)
//  - bare regions of their own seeds on the explicit world's terrain (round its middle, a city and its towns (fun/settled.c); world_only.c: its heights, no player, no
//    streaming), from their towns step: the real region_towns_system, homes_spawn_system and town_roads_system, until
//    every region's towns are placed (no GenerateTowns) and every town's roads are done (a 300 frame cap); the later
//    modules' work goes on as it would (dungeons, population)
//  - run: bash bsh/tst.sh town_fixture_homes
#define zox_tst_homes_regions_count 4
entity zox_tst_homes_regions[zox_tst_homes_regions_count];
int zox_tst_homes_frames = 0;

byte zox_tst_town_fixture_homes_ready(ecs* world) {
    const entity terrain = zox_tst_world_ready(world);
    if (!terrain) {
        return 0;
    }
    const int length = octree_size(zox_getv(terrain, NodeDepth)) * region_dividor;
    if (!zox_tst_homes_regions[0]) {
        for (int i = 0; i < zox_tst_homes_regions_count; i++) {
            const int2 position = { i & 1, i >> 1 };
            zox_tst_homes_regions[i] = spawn_region(world, prefab_region, terrain, 1234 + i * 7919, position, int2_one,
                int2_scale1(position, length), int2_single(length));
            const entity done[] = { zox_id(GenerateMountains) };
            zox_tst_generate_from(world, zox_tst_homes_regions[i], done, 1);  // from its towns on
        }
        return 0;
    }
    zox_tst_waiting = "the regions' towns, homes and roads";
    byte busy = 0;
    for (int i = 0; i < zox_tst_homes_regions_count; i++) {
        const entity region = zox_tst_homes_regions[i];
        busy |= zox_has(region, GenerateTowns);
        entity towns[zox_children_capacity];
        const uint count = zox_get_children_by_id(world, region, towns, zox_children_capacity, zox_id(Town));
        for (uint j = 0; j < count; j++) {
            busy |= zox_getv(towns[j], GenerateTown) != 0;
        }
    }
    zox_tst_progress(zox_tst_homes_frames);
    return !busy || ++zox_tst_homes_frames > 300;
}

void zox_tst_town_fixture_homes_check(ecs* world) {
    entity towns[256];
    uint towns_count = 0;
    for (int i = 0; i < zox_tst_homes_regions_count; i++) {
        towns_count += zox_get_children_by_id(world, zox_tst_homes_regions[i], towns + towns_count, 256 - towns_count, zox_id(Town));
    }
    zox_tst_check(zox_tst_homes_frames <= 300, "the regions' towns, homes and roads never finished");
    int homes_total = 0, outside = 0, overlaps = 0, peaked = 0, types = 0, on_square = 0, doors_off_road = 0, gates_off_wall = 0;
    int road_segments = 0, roads_through_homes = 0, homes_in_walls = 0;
    int road_crossings_logged = 0;
    for (uint t = 0; t < towns_count; t++) {
        const int2 tc = zox_getv(towns[t], BlockPosition2);
        const byte2 ts = zox_getv(towns[t], TownSize);
        // its gate in a wall: on its edge, and its roads (fun/town.c)
        const int2 gate = town_gate_point(world, towns[t]);
        const TownShape shape = town_shape_of(world, towns[t]);
        gates_off_wall += town_shape_depth(&shape, gate) < 0 || town_shape_depth(&shape, gate) >= 1.5f;
        gates_off_wall += abs(gate.x - tc.x) > ts.x / 2 || abs(gate.y - tc.y) > ts.y / 2;
        // its homes inside its walls' curve
        {
            entity hs[zox_children_capacity];
            const uint hc = zox_get_children_by_id(world, towns[t], hs, zox_children_capacity, zox_id(Home));
            for (uint a = 0; a < hc; a++) {
                const TownHome h = town_home(world, hs[a]);
                for (byte c = 0; c < 4; c++) {
                    homes_in_walls += !town_inside(&shape, (int2) { h.center.x + (c & 1 ? 1 : -1) * h.half.x,
                        h.center.y + (c & 2 ? 1 : -1) * h.half.y }, 0);
                }
            }
        }
        const RoadSegments* roads = zox_get(towns[t], RoadSegments);
        road_segments += roads->length / 2;
        entity homes[zox_children_capacity];
        const uint count = zox_get_children_by_id(world, towns[t], homes, zox_children_capacity, zox_id(Home));
        for (uint a = 0; a < count; a++) {
            const int2 c = zox_getv(homes[a], BlockPosition2);
            const byte2 s = zox_getv(homes[a], HomeSize);
            outside += c.x - s.x / 2 < tc.x - ts.x / 2 || c.x + s.x / 2 > tc.x + ts.x / 2 ||
                c.y - s.y / 2 < tc.y - ts.y / 2 || c.y + s.y / 2 > tc.y + ts.y / 2;
            peaked += home_type(zox_getv(homes[a], HomeStyle))->peaked;
            types |= 1 << zox_getv(homes[a], HomeStyle);
            // off the square, a road from its door
            on_square += abs(c.x - tc.x) <= s.x / 2 + town_square_half && abs(c.y - tc.y) <= s.y / 2 + town_square_half;
            const TownHome h = town_home(world, homes[a]);
            const int2 door = int2_add(h.center, build_turn(h.facing, 0, home_half_local(&h).y + 1));
            const byte off_road = !road_segments_at(roads, door, town_road_half + 0.5f, NULL);
            doors_off_road += off_road;
            if (off_road) {
                zox_log("[tst] town_homes a door off road: home [%ix%i] half [%ix%i] facing [%i], its door [%ix%i], the town at [%ix%i] size [%ix%i]",
                    h.center.x, h.center.y, h.half.x, h.half.y, h.facing, door.x, door.y, tc.x, tc.y, s.x, s.y);
            }
            // along each road's middle a block at a time, not inside this home (its own door's road starts in its margin)
            for (int r = 0; r + 1 < roads->length; r += 2) {
                const int3 p = roads->value[r], q = roads->value[r + 1];
                const int steps = int_max(abs(q.x - p.x), abs(q.z - p.z));
                for (int k = 0; k <= steps; k++) {
                    const float f = steps ? (float) k / steps : 0;
                    const int2 g = { (int) roundf(p.x + (q.x - p.x) * f), (int) roundf(p.z + (q.z - p.z) * f) };
                    const byte crossing = abs(g.x - h.center.x) <= h.half.x && abs(g.y - h.center.y) <= h.half.y;
                    roads_through_homes += crossing;
                    if (crossing && road_crossings_logged++ < 4) {
                        zox_log("[tst] town_homes crossing: town seed [%i] centre [%i %i] size [%i %i] walls [%i] gate [%i %i], home [%i %i] half [%i %i] facing [%i], road [%i %i] > [%i %i] at [%i %i]",
                            zox_getv(towns[t], Seed), tc.x, tc.y, ts.x, ts.y, zox_getv(towns[t], WallThickness),
                            zox_getv(towns[t], TownGateSide), zox_getv(towns[t], TownGateAt), h.center.x, h.center.y,
                            h.half.x, h.half.y, h.facing, p.x, p.z, q.x, q.z, g.x, g.y);
                        if (road_crossings_logged == 1) {
                            for (uint b = 0; b < count; b++) {
                                const TownHome other = town_home(world, homes[b]);
                                zox_log("[tst] town_homes fixture: home [%i %i] half [%i %i] style [%i] floor [%i] facing [%i] height [%i]",
                                    other.center.x, other.center.y, other.half.x, other.half.y, other.style, other.floor,
                                    other.facing, other.height);
                            }
                        }
                    }
                }
            }
            for (uint b = 0; b < a; b++) {
                const int2 d = zox_getv(homes[b], BlockPosition2);
                const byte2 r = zox_getv(homes[b], HomeSize);
                overlaps += abs(c.x - d.x) <= (s.x + r.x) / 2 && abs(c.y - d.y) <= (s.y + r.y) / 2;
            }
        }
        homes_total += count;
    }
    zox_log("[tst] [metric] town_homes [%i] towns [%i] homes, [%i] peaked, [%i] road segments", towns_count, homes_total, peaked, road_segments);
    zox_tst_check(!roads_through_homes, "[%i] road blocks cross homes", roads_through_homes);
    zox_tst_check(homes_total, "no homes in the region's towns");
    zox_tst_check(__builtin_popcount(types) >= 3, "the towns' homes are of [%i] types (mask [%i]), not 3 or more", __builtin_popcount(types), types);
    zox_tst_check(!outside, "[%i] homes outside their towns", outside);
    zox_tst_check(!overlaps, "[%i] homes overlap", overlaps);
    zox_tst_check(!on_square, "[%i] homes on their town's square", on_square);
    zox_tst_check(!doors_off_road, "[%i] homes' doors have no road", doors_off_road);
    zox_tst_check(!gates_off_wall, "[%i] gates aren't on their town's wall", gates_off_wall);
    zox_tst_check(!homes_in_walls, "[%i] home corners in or past their town's walls", homes_in_walls);
}

void zox_tsts_town_maps(ecs* world) {
    zox_tst_add("town_fixture_maps", zox_tst_town_fixture_maps_ready, zox_tst_town_fixture_maps_check, 60);
    zox_tst_set_setup("town_fixture_maps", NULL, 1);
    zox_tst_add("town_fixture_homes", zox_tst_town_fixture_homes_ready, zox_tst_town_fixture_homes_check, 60);
    zox_tst_set_setup("town_fixture_homes", NULL, 1);
    zox_tst_add("home_roofs", zox_tst_home_roofs_ready, zox_tst_home_roofs_check, 120);
    zox_tst_set_setup("home_roofs", NULL, 1);
    zox_tst_add("glow_light", zox_tst_glow_light_ready, zox_tst_glow_light_check, 120);
    zox_tst_set_setup("glow_light", NULL, 1);
}
