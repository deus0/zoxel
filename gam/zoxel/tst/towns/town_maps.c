// tst: town_maps, towns draw into every tunk they cross, walls join up across tunk edges
//  - each generated tunk at full detail: for every town in its region, every column of the tunk inside it
//    (not region_tunk_box, which the maps use to draw)
//  - its wall's band (its curve, fun/town.c) is wall (a wall, edge, spike or the gate), every column inside it marked
//  - counts towns crossing tunks, so walls drawn by more than one tunk are checked
//  - run: bash bsh/tst.sh town_maps
int zox_tst_town_maps_frames = 0;

byte zox_tst_town_maps_ready(ecs* world) {
    if (!zox_tst_player_spawn_ready(world)) {
        return 0;
    }
    // the nearby tunks drawn: some done, none still generating (no Generating once its town map is drawn), a
    //  300 frame cap for the checks to say what's missing
    zox_tst_waiting = "towns to draw into tunks";
    int drawn = 0, generating = 0;
    iter it = zox_children(world, local_terrain);
    while (zox_children_next(it)) {
        for (int i = 0; i < it.count; i++) {
            const entity tunk = it.entities[i];
            if (zox_has(tunk, TownMap) && zox_has(tunk, Tunk)) {
                drawn += !zox_has(tunk, Generating);
                generating += zox_has(tunk, Generating);
            }
        }
    }
    return (drawn > 1 && !generating) || ++zox_tst_town_maps_frames > 300;
}

static inline byte zox_tst_is_town_wall(byte value) {
    return value == zox_town_type_wall || value == zox_town_type_wall_edge ||
        value == zox_town_type_wall_spike || value == zox_town_type_gate;
}

void zox_tst_town_maps_check(ecs* world) {
    int tunks = 0, columns = 0, ring_wrong = 0, inside_unmarked = 0;
    int grass_zones = 0, bare_zones = 0;
    // towns seen, and how many tunks each was drawn in
    entity towns_seen[256];
    int towns_tunks[256];
    int towns_count = 0;
    iter it2 = zox_children(world, local_terrain);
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
                            ring_wrong += !zox_tst_is_town_wall(value);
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
    zox_tst_check(towns_count > 0, "no towns drawn near the player in [%i] tunks", tunks);
    zox_tst_check(crossing > 0, "no town crosses tunks, the across tunks case isn't checked");
    zox_tst_check(!ring_wrong, "[%i] columns in a town's wall band aren't wall", ring_wrong);
    zox_tst_check(!inside_unmarked, "[%i] columns inside a town aren't marked", inside_unmarked);
    zox_tst_check(grass_zones > 0, "no open town ground checked for grass");
    zox_tst_check(!bare_zones, "[%i] of [%i] open town columns are bare dirt, not grass", bare_zones, grass_zones);
}

// tst: town_maps_empty, a tunk in a region with no towns still finishes (the rare terrain loading stall)
//  - a done tunk's region loses its towns, the tunk goes back to its towns step, it ends (no Generating)
//  - it used to stay at the towns step forever, its chunks waited on it and the player's spawn on them
//  - run: bash bsh/tst.sh town_maps_empty
entity zox_tst_empty_tunk = 0;
double zox_tst_empty_time = 0;

byte zox_tst_town_maps_empty_ready(ecs* world) {
    if (!zox_tst_player_spawn_ready(world)) {
        return 0;
    }
    if (!zox_tst_empty_tunk) {
        zox_tst_waiting = "a finished tunk with a region";
        iter it2 = zox_children(world, local_terrain);
        while (zox_children_next(it2)) {
            for (int i = 0; i < it2.count && !zox_tst_empty_tunk; i++) {
                const entity tunk = it2.entities[i];
                RegionTunk rt;
                if (!zox_has(tunk, TownMap) || !zox_has(tunk, TunkPosition) || zox_has(tunk, Generating) ||
                    !region_tunk_begin(world, tunk, zox_getv(tunk, TunkLod), zox_getv(tunk, TunkPosition), &rt)) {
                    continue;
                }
                entity towns[zox_children_capacity];
                const uint towns_length = zox_get_children_by_id(world, rt.region, towns, zox_children_capacity, zox_id(Town));
                for (uint j = 0; j < towns_length; j++) {
                    zox_delete(towns[j]);
                }
                const entity done[] = { zox_id(GenerateBiomes), zox_id(GenerateHeights), zox_id(GenerateVegetation), zox_id(GenerateMountains) };
                zox_tst_generate_from(world, tunk, done, 4);
                zox_tst_empty_tunk = tunk;
                zox_tst_empty_time = zox_current_time;
                zox_log("[tst] tunk [%s] back to its towns step, its region's [%i] towns deleted", zox_get_name(tunk), towns_length);
            }
        }
        return 0;
    }
    zox_tst_waiting = "the tunk to finish";
    return !zox_has(zox_tst_empty_tunk, Generating) || zox_current_time - zox_tst_empty_time > 5;
}

void zox_tst_town_maps_empty_check(ecs* world) {
    zox_tst_check(zox_valid(zox_tst_empty_tunk), "no tunk tested");
    if (zox_valid(zox_tst_empty_tunk)) {
        const byte generate = zox_has(zox_tst_empty_tunk, Generating);
        zox_tst_check(!generate, "the tunk in a region with no towns is stuck generating");
    }
}

// tst: town_homes, homes are placed inside their towns, apart from each other, a few a town, styles mixed
//  - off their town's square, a road from each door, its gate on its wall (towns/fun/town.c)
//  - its roads go round its homes: no road's middle line crosses a home (they cut through them before)
//  - run: bash bsh/tst.sh town_homes
byte zox_tst_town_homes_ready(ecs* world) {
    return zox_tst_player_spawn_ready(world);
}

void zox_tst_town_homes_check(ecs* world) {
    const entity region = zox_tst_player_region(world);
    zox_tst_check(zox_valid(region), "no region under the player");
    entity towns[zox_children_capacity];
    const uint towns_count = zox_valid(region) ? zox_get_children_by_id(world, region, towns, zox_children_capacity, zox_id(Town)) : 0;
    int homes_total = 0, outside = 0, overlaps = 0, peaked = 0, on_square = 0, doors_off_road = 0, gates_off_wall = 0;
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
    zox_tst_check(!outside, "[%i] homes outside their towns", outside);
    zox_tst_check(!overlaps, "[%i] homes overlap", overlaps);
    zox_tst_check(!on_square, "[%i] homes on their town's square", on_square);
    zox_tst_check(!doors_off_road, "[%i] homes' doors have no road", doors_off_road);
    zox_tst_check(!gates_off_wall, "[%i] gates aren't on their town's wall", gates_off_wall);
    zox_tst_check(!homes_in_walls, "[%i] home corners in or past their town's walls", homes_in_walls);
}

// tst: home_glow, a home's glow stone is set into its roof and lights the room under it (towns/sys/walls.c)
//  - run: bash bsh/tst.sh home_glow

byte zox_tst_home_glow_ready(ecs* world) {
    if (!zox_tst_player_spawn_ready(world)) {
        return 0;
    }
    zox_tst_waiting = "lights to flood";
    const entity terrain = zox_get_link(world, zox_tst_player_character(world), TerrainLink);
    return !zox_tst_terrain_busy(world, terrain);
}

void zox_tst_home_glow_check(ecs* world) {
    const entity character = zox_tst_player_character(world);
    const entity terrain = zox_get_link(world, character, TerrainLink);
    const entity realm = zox_get_link(world, character, RealmLink);
    const entity glow = zox_get_child_by_id(world, realm, zox_id(BlockGlowStone));
    zox_tst_check(zox_valid(glow), "the realm has no glow stone block");
    if (!zox_valid(glow)) {
        return;
    }
    const int glow_id = zox_getv(glow, BlockIndex);
    const byte depth = zox_getv(terrain, NodeDepth);
    const int length = octree_size(depth);
    const ChunkLinks* chunks = zox_get(terrain, ChunkLinks);
    const entity region = zox_tst_player_region(world);
    entity towns[zox_children_capacity];
    const uint towns_count = zox_valid(region) ? zox_get_children_by_id(world, region, towns, zox_children_capacity, zox_id(Town)) : 0;
    int found = 0, lit = 0;
    for (uint t = 0; t < towns_count; t++) {
        entity homes[zox_children_capacity];
        const uint count = zox_get_children_by_id(world, towns[t], homes, zox_children_capacity, zox_id(Home));
        for (uint h = 0; h < count; h++) {
            const int2 c = zox_getv(homes[h], BlockPosition2);
            // up the column for the glow stone
            for (int y = -64; y < 128; y++) {
                const int3 block = { c.x, y, c.y };
                if (terrain_voxel_at(world, terrain, block) != glow_id) {
                    continue;
                }
                found++;
                // the room under it is lit by it (roofed, the sun doesn't reach in, only through the door)
                const int3 above = { c.x, y - 1, c.y };
                const int3 chunk_position = block_position_to_chunk_position(above, depth);
                const entity chunk = int3_hashmap_get(chunks->value, chunk_position);
                if (zox_valid(chunk) && zox_has(chunk, LightOctree)) {
                    const byte3 local = { above.x - chunk_position.x * length, above.y - chunk_position.y * length, above.z - chunk_position.z * length };
                    const byte light = chunk_light_brightest(world, chunk, depth, local);
                    lit += light > darklight + 50;
                }
                break;
            }
        }
    }
    zox_log("[tst] [metric] home_glow [%i] glow stones found, [%i] lit around", found, lit);
    zox_tst_check(found, "no glow stones on the homes");
    zox_tst_check(lit == found, "[%i] of [%i] glow stones don't light the room under them", found - lit, found);
}

// tst: block_table, a realm saves its block table once generated (chunks3/io/sys/block_table.c): blocks.txt in its
//  folder, a line a block, in BlockLinks order
//  - run: bash bsh/tst.sh block_table
void zox_tst_block_table_check(ecs* world) {
    const entity character = zox_tst_player_character(world);
    const entity realm = zox_get_link(world, character, RealmLink);
    zox_tst_check(zox_has(realm, FolderPath), "the realm has no folder");
    if (!zox_has(realm, FolderPath)) {
        return;
    }
    char* path = join_path(zox_get(realm, FolderPath)->value, "blocks.txt");
    static char keys[block_table_max][block_table_key];
    const int lines = block_table_read(path, keys);
    const BlockLinks* blocks = zox_get(realm, BlockLinks);
    zox_log("[tst] [metric] block_table [%i] lines, [%i] blocks, [%s]", lines, blocks->length, path);
    zox_tst_check(lines == blocks->length, "[%s] has [%i] lines for [%i] blocks", path, lines, blocks->length);
    int wrong = 0;
    for (int i = 0; i < lines && i < blocks->length; i++) {
        char key[block_table_key];
        block_table_key_of(world, blocks->value[i], key);
        wrong += strcmp(key, keys[i]) != 0;
    }
    zox_tst_check(!wrong, "[%i] lines don't match their block", wrong);
    free(path);
}

// tst: home_foundations, homes stand level on their ground (towns/fun/home.c): the ground under them levelled to
//  their floor (the terrain at their middle), steps a block at a time from their doors
//  - each home in full detail chunks (near the player): inside, its floor block is solid and the room over it air or
//    furniture (its beds, tables, stairs)
void zox_tst_home_foundations_setup() {
    terrain_lod_near = 3;
    zox_settings_set_by_args("Near RD");
}

//  - in front of its door, the ground's top steps at most a block a column (until something built stands there)
//  - its doorway open or holding its door, facing any way (HomeFacing, built in its own frame, fun/build.c)
//  - run: bash bsh/tst.sh home_foundations
void zox_tst_home_foundations_check(ecs* world) {
    const entity character = zox_tst_player_character(world);
    const entity terrain = zox_get_link(world, character, TerrainLink);
    const entity realm = zox_get_link(world, character, RealmLink);
    const int door_id = zox_tst_block_id(world, realm, zox_id(BlockDoor));
    const int bed_id = zox_tst_block_id(world, realm, zox_id(BlockBed));
    const int filler_id = zox_tst_block_id(world, realm, zox_id(BlockFiller));
    const int table_id = zox_tst_block_id(world, realm, zox_id(BlockTable));
    const int stairs_id = zox_tst_block_id(world, realm, zox_id(BlockStairs));
    const float3 player = float3_divide_float(zox_getv(character, Position3D), zox_getv(terrain, BlockScale));
    const entity region = zox_tst_player_region(world);
    TerrainHeights heights;
    const byte has_heights = terrain_heights_begin(world, terrain, &heights);
    zox_tst_check(has_heights, "no natural terrain heights to compare the homes against");
    entity towns[zox_children_capacity];
    const uint towns_count = zox_valid(region) ? zox_get_children_by_id(world, region, towns, zox_children_capacity, zox_id(Town)) : 0;
    int homes_checked = 0, levels_wrong = 0, ground_floors_missing = 0, floors_wrong = 0, rooms_filled = 0, doors_shut = 0, steps_checked = 0, steps_wrong = 0;
    int rooms_logged = 0;
    for (uint t = 0; t < towns_count; t++) {
        entity homes[zox_children_capacity];
        const uint count = zox_get_children_by_id(world, towns[t], homes, zox_children_capacity, zox_id(Home));
        for (uint k = 0; k < count; k++) {
            const TownHome h = town_home(world, homes[k]);
            // full detail chunks only, far ones are lods
            if (fabsf(h.center.x - player.x) > 40 || fabsf(h.center.y - player.z) > 40) {
                continue;
            }
            const int floor = h.floor;
            if (terrain_voxel_at(world, terrain, (int3) { h.center.x, floor + 1, h.center.y }) < 0) {
                continue;
            }
            homes_checked++;
            const int natural = has_heights ? terrain_height_at(&heights, h.center) : h.floor + 2;
            levels_wrong += h.floor != int_clamp(natural - 1, 0, 255);
            ground_floors_missing += terrain_voxel_at(world, terrain, (int3) { h.center.x, natural, h.center.y }) == 0;
            for (int x = h.center.x - h.half.x + 1; x < h.center.x + h.half.x; x++) {
                for (int z = h.center.y - h.half.y + 1; z < h.center.y + h.half.y; z++) {
                    floors_wrong += terrain_voxel_at(world, terrain, (int3) { x, floor + 1, z }) == 0;
                    const int room = terrain_voxel_at(world, terrain, (int3) { x, floor + 2, z });
                    const int filled = room > 0 && room != bed_id && room != filler_id && room != table_id && room != stairs_id;
                    rooms_filled += filled;
                    if (filled && rooms_logged++ < 12) {
                        const TownShape shape = town_shape_of(world, towns[t]);
                        zox_log("[tst] home_foundations filled: home [%i %i] half [%i %i] floor [%i] facing [%i], at [%i %i %i] voxel [%i %s], column [%i %i %i %i], town value [%i] wall depth [%.2f]",
                            h.center.x, h.center.y, h.half.x, h.half.y, floor, h.facing, x, floor + 2, z, room,
                            zox_tst_block_name(world, realm, room),
                            terrain_voxel_at(world, terrain, (int3) { x, floor - 1, z }),
                            terrain_voxel_at(world, terrain, (int3) { x, floor, z }),
                            terrain_voxel_at(world, terrain, (int3) { x, floor + 1, z }),
                            terrain_voxel_at(world, terrain, (int3) { x, floor + 3, z }),
                            town_wall_value(&shape, (int2) { x, z }), town_shape_depth(&shape, (int2) { x, z }));
                    }
                }
            }
            // its doorway open, its steps from its floor block (floor + 1) out of it, the way it faces (its own frame)
            const int2 half = home_half_local(&h);
            const int2 door = int2_add(h.center, build_turn(h.facing, 0, half.y));
            const int doorway = terrain_voxel_at(world, terrain, (int3) { door.x, floor + 2, door.y });
            doors_shut += doorway > 0 && doorway != door_id;
            for (int lx = -home_door_width / 2; lx <= home_door_width / 2; lx++) {
                int last = floor + 1;
                for (int d = 1; d <= home_steps; d++) {
                    const int2 g = int2_add(h.center, build_turn(h.facing, lx, half.y + d));
                    const int x = g.x, z = g.y;
                    // the ground's top near its floor, stopping at something built (a wall, another home)
                    if (terrain_voxel_at(world, terrain, (int3) { x, floor + 3, z }) != 0) {
                        break;
                    }
                    // or at another home's levelled ground (its margin, a block round it)
                    byte neighbour = 0;
                    for (uint k2 = 0; k2 < count && !neighbour; k2++) {
                        const TownHome o = town_home(world, homes[k2]);
                        neighbour = k2 != k && abs(x - o.center.x) <= o.half.x + 1 && abs(z - o.center.y) <= o.half.y + 1;
                    }
                    if (neighbour) {
                        break;
                    }
                    int top = floor - home_steps - 2;
                    for (int y = floor + 2; y >= floor - home_steps - 2; y--) {
                        if (terrain_voxel_at(world, terrain, (int3) { x, y, z }) > 0) {
                            top = y;
                            break;
                        }
                    }
                    steps_checked++;
                    steps_wrong += abs(top - last) > 1;
                    last = top;
                }
            }
        }
    }
    zox_log("[tst] [metric] home_foundations [%i] homes, wrong natural levels [%i], floors missing at ground [%i], floors missing [%i], rooms filled [%i], doors shut [%i], steps [%i] too tall [%i]",
        homes_checked, levels_wrong, ground_floors_missing, floors_wrong, rooms_filled, doors_shut, steps_checked, steps_wrong);
    zox_tst_check(!levels_wrong, "[%i] homes aren't one block below the previous foundation datum", levels_wrong);
    zox_tst_check(!ground_floors_missing, "[%i] homes have no floor block at natural ground level", ground_floors_missing);
    zox_tst_check(!doors_shut, "[%i] homes' doorways are walled up", doors_shut);
    zox_tst_check(homes_checked, "no homes near the player to check");
    zox_tst_check(!floors_wrong, "[%i] columns of homes have no floor (holes)", floors_wrong);
    zox_tst_check(!rooms_filled, "[%i] columns of homes' rooms are filled in", rooms_filled);
    zox_tst_check(!steps_wrong, "[%i] of [%i] steps from doors are taller than a block", steps_wrong, steps_checked);
}

// tst: town_view, a screenshot over the nearest town looking down (tst/town_view.bmp, --nohud from tst.sh), to see its
//  homes, which way they face, its roads; add --1080p to see it at the game's size
//  - a world with a town by its start (666, unless zox_tst_seed is given): a random one may have none
//  - run: bash bsh/tst.sh town_view
void zox_tst_town_view_setup() {
    setenv("zox_tst_seed", "666", 0);    // one given is kept
}

byte zox_tst_town_view_stage = 0;
double zox_tst_town_view_time = 0;

byte zox_tst_town_view_ready(ecs* world) {
    if (!zox_tst_town_view_stage) {
        if (!zox_tst_player_spawn_ready(world)) {
            return 0;
        }
        zox_tst_town_view_stage = 1;
        zox_tst_town_view_time = zox_current_time;
    }
    zox_tst_waiting = "the town view";
    zox_tst_progress(zox_tst_town_view_stage);
    const entity character = zox_tst_player_character(world);
    const entity terrain = zox_get_link(world, character, TerrainLink);
    const float scale = zox_getv(terrain, BlockScale);
    // over the town nearest the player, across all regions; regions without towns are valid
    const float3 player = zox_getv(character, Position3D);
    const int2 player_block = { player.x / scale, player.z / scale };
    entity town_entity = 0;
    float closest = 0;
    iter regions = zox_children(world, terrain);
    while (zox_children_next(regions)) {
        for (int r = 0; r < regions.count; r++) {
            const entity region = regions.entities[r];
            if (!zox_has(region, Region)) {
                continue;
            }
            entity towns[zox_children_capacity];
            const uint count = zox_get_children_by_id(world, region, towns, zox_children_capacity, zox_id(Town));
            for (uint t = 0; t < count; t++) {
                const float distance = int2_distance(zox_getv(towns[t], BlockPosition2), player_block);
                if (!zox_valid(town_entity) || distance < closest) {
                    town_entity = towns[t];
                    closest = distance;
                }
            }
        }
    }
    if (!zox_valid(town_entity)) {
        zox_tst_check(0, "no town in the world's regions");
        return 1;
    }
    const int2 town = zox_getv(town_entity, BlockPosition2);
    // above its homes' floors, back from its middle (the camera faces +z), the fog thinned to see across it
    entity homes[zox_children_capacity];
    const uint homes_count = zox_get_children_by_id(world, town_entity, homes, zox_children_capacity, zox_id(Home));
    const int ground = homes_count ? zox_getv(homes[0], HomeFloor) : 32;
    fog_density = 0.008f;
    zox_setv(character, Position3D, ((float3) { town.x * scale, (ground + 44) * scale, (town.y - 36) * scale }));
    zox_setv(character, Velocity3D, float3_zero);
    zox_add(character, Invisible);
    const entity skeleton = get_skeleton(world, character);
    zox_tst_head_camera_pitch(world, skeleton, -0.85f);
    if (zox_tst_town_view_stage == 1) {
        if (zox_current_time - zox_tst_town_view_time < 6) {
            return 0;
        }
        snprintf(zox_screenshot_request, sizeof(zox_screenshot_request), "%s", zox_tst_path("town_view.bmp"));
        zox_tst_town_view_stage = 2;
        return 0;
    }
    return !zox_screenshot_request[0];
}

void zox_tst_town_view_check(ecs* world) {
    (void) world;
    zox_tst_check(zox_tst_clouds_share(zox_tst_path("town_view.bmp")) >= 0, "no screenshot saved");
}
