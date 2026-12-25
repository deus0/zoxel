// tst: town_furniture, homes have a door and a bed, towns street lamps, regions highways (towns/sys/walls.c)
//  - each home in the player's region drawn at full detail: a door in its doorway (its base, a filler over it whose
//    block data leads back down) and a bed in its back corner (its base, a filler beside it), a table at its head with
//    a table lamp or, in some homes, a pot plant on it (each its base, facing); the realm's window passes light
//  - each street lamp column drawn at full detail: the lamp on the ground, two fillers over it leading back down
//    and a village's torches stand on it
//  - run: bash bsh/tst.sh town_furniture

// a voxel's block data in a loaded chunk at full detail, -1 if it isn't loaded or not at full detail
static inline int zox_tst_furniture_data(ecs* world, entity terrain, int3 block, int* voxel) {
    const byte depth = zox_getv(terrain, NodeDepth);
    const int length = octree_size(depth);
    const int3 chunk_position = block_position_to_chunk_position(block, depth);
    const entity chunk = int3_hashmap_get(zox_get(terrain, ChunkLinks)->value, chunk_position);
    if (!zox_valid(chunk) || !zox_has(chunk, BlockDatas) || zox_getv(chunk, NodeDepth) != depth ||
        zox_has(chunk, Generating)) {
        return -1;
    }
    const byte3 local = { block.x - chunk_position.x * length, block.y - chunk_position.y * length, block.z - chunk_position.z * length };
    spinlock* lock = zox_octree_lock(world, chunk);
    zox_octree_lock_begin(lock);
    *voxel = getv_VoxelNode(zox_get(chunk, VoxelNode), depth, local);
    const int data = get_block_data(zox_get(chunk, BlockDatas), local);
    zox_octree_lock_end(lock);
    return data;
}

// a sized block's base and filler at offset from it: 1 if right, 0 if wrong, -1 if not drawn at full detail
static inline int zox_tst_furniture_at(ecs* world, entity terrain, int3 base, int3 filler_offset, int base_id, int filler_id) {
    int voxel = 0, filler_voxel = 0;
    const int base_data = zox_tst_furniture_data(world, terrain, base, &voxel);
    const int3 filler = int3_add(base, filler_offset);
    const int filler_data = zox_tst_furniture_data(world, terrain, filler, &filler_voxel);
    if (base_data < 0 || filler_data < 0) {
        return -1;
    }
    return voxel == base_id && base_data && filler_voxel == filler_id && filler_data &&
        int3_equals(int3_add(filler, block_offset_decode(filler_data)), base);
}

void zox_tst_town_furniture_check(ecs* world) {
    const entity character = zox_tst_player_character(world);
    const entity terrain = zox_get_link(world, character, TerrainLink);
    const entity realm = zox_get_link(world, character, RealmLink);
    const int door_id = zox_tst_block_id(world, realm, zox_id(BlockDoor));
    const int bed_id = zox_tst_block_id(world, realm, zox_id(BlockBed));
    const int lamp_id = zox_tst_block_id(world, realm, zox_id(BlockLamp));
    const int filler_id = zox_tst_block_id(world, realm, zox_id(BlockFiller));
    const int torch_id = zox_tst_block_id(world, realm, zox_id(BlockTorch));
    const int table_id = zox_tst_block_id(world, realm, zox_id(BlockTable));
    const int table_lamp_id = zox_tst_block_id(world, realm, zox_id(BlockTableLamp));
    const int pot_plant_id = zox_tst_block_id(world, realm, zox_id(BlockPotPlant));
    const entity window = zox_get_child_by_id(world, realm, zox_id(BlockWindow));
    zox_tst_check(table_id && table_lamp_id && zox_valid(window), "the realm lacks a table [%i], table lamp [%i] or window",
        table_id, table_lamp_id);
    zox_tst_check(zox_valid(window) && zox_getv(window, BlockLightPass) == 1, "the realm's window doesn't pass light");
    zox_tst_check(door_id && bed_id && lamp_id && filler_id, "the realm lacks a door [%i], bed [%i], lamp [%i] or filler [%i]",
        door_id, bed_id, lamp_id, filler_id);
    if (!door_id || !bed_id || !lamp_id || !filler_id) {
        return;
    }
    const entity region = zox_tst_player_region(world);
    entity towns[zox_children_capacity];
    const uint towns_count = zox_valid(region) ? zox_get_children_by_id(world, region, towns, zox_children_capacity, zox_id(Town)) : 0;
    int homes = 0, doors = 0, beds = 0, tables = 0;
    for (uint t = 0; t < towns_count; t++) {
        entity children[zox_children_capacity];
        const uint count = zox_get_children_by_id(world, towns[t], children, zox_children_capacity, zox_id(Home));
        for (uint k = 0; k < count; k++) {
            const TownHome h = town_home(world, children[k]);
            const int2 half = home_half_local(&h);
            const int2 door = int2_add(h.center, build_turn(h.facing, 0, half.y));
            const int door_ok = zox_tst_furniture_at(world, terrain, (int3) { door.x, h.floor + 2, door.y }, (int3) { 0, 1, 0 }, door_id,
                block_filler_voxel(world, realm, zox_get_child_by_id(world, realm, zox_id(BlockDoor))));
            const int2 bed = int2_add(h.center, build_turn(h.facing, -half.x + 1, -half.y + 1));
            const int2 bed_end = build_turn(h.facing, 1, 0);
            const int bed_ok = zox_tst_furniture_at(world, terrain, (int3) { bed.x, h.floor + 2, bed.y }, (int3) { bed_end.x, 0, bed_end.y }, bed_id, filler_id);
            const int2 table = int2_add(h.center, build_turn(h.facing, -half.x + 1, -half.y + 2));
            int table_voxel = 0, lamp_voxel = 0;
            const int table_data = zox_tst_furniture_data(world, terrain, (int3) { table.x, h.floor + 2, table.y }, &table_voxel);
            const int lamp_data = zox_tst_furniture_data(world, terrain, (int3) { table.x, h.floor + 3, table.y }, &lamp_voxel);
            if (door_ok < 0 || bed_ok < 0 || table_data < 0 || lamp_data < 0) {
                continue;
            }
            tables += table_voxel == table_id && table_data && (lamp_voxel == table_lamp_id || (lamp_voxel && lamp_voxel == pot_plant_id)) && lamp_data;
            homes++;
            doors += door_ok;
            beds += bed_ok;
        }
    }
    // street lamps and highways in its drawn tunks at full detail
    int lamps = 0, lamps_ok = 0, torches = 0, torches_ok = 0, highway_columns = 0;
    iter it2 = zox_children(world, local_terrain);
    while (zox_children_next(it2)) {
        for (int i = 0; i < it2.count; i++) {
            const entity tunk = it2.entities[i];
            RegionTunk rt;
            if (!zox_has(tunk, TownMap) || !zox_has(tunk, TunkPosition) || zox_has(tunk, Generating) ||
                !region_tunk_begin(world, tunk, zox_getv(tunk, TunkLod), zox_getv(tunk, TunkPosition), &rt) ||
                rt.depth_difference != 1 || rt.region != region) {
                continue;
            }
            const TownMap* town_map = zox_get(tunk, TownMap);
            const HeightMap* height_map = zox_get(tunk, HeightMap);
            const byte lod = zox_getv(tunk, TunkLod);
            if (!made_TownMap(town_map, lod) || !made_HeightMap(height_map, lod)) {
                continue;
            }
            int2 position;
            for (position.x = 0; position.x < rt.length; position.x++) {
                for (position.y = 0; position.y < rt.length; position.y++) {
                    const byte2 column = { position.x, position.y };
                    const byte value = getv_TownMap(town_map, lod, column);
                    highway_columns += value == zox_town_type_highway;
                    if (value == zox_town_type_torch) {
                        const int2 t = region_tunk_global(&rt, position);
                        int voxel = 0;
                        const int data = zox_tst_furniture_data(world, terrain, (int3) { t.x, getv_HeightMap(height_map, lod, column) + 1, t.y }, &voxel);
                        torches += data >= 0;
                        torches_ok += data > 0 && voxel == torch_id;
                    }
                    if (value != zox_town_type_lamp) {
                        continue;
                    }
                    const int2 g = region_tunk_global(&rt, position);
                    const int3 base = { g.x, getv_HeightMap(height_map, lod, column) + 1, g.y };
                    const int low = zox_tst_furniture_at(world, terrain, base, (int3) { 0, 1, 0 }, lamp_id, filler_id);
                    const int high = zox_tst_furniture_at(world, terrain, base, (int3) { 0, 2, 0 }, lamp_id, filler_id);
                    if (low < 0 || high < 0) {
                        continue;
                    }
                    lamps++;
                    lamps_ok += low && high;
                }
            }
        }
    }
    zox_log("[tst] [metric] town_furniture towns [%i] homes [%i] doors [%i] beds [%i] tables [%i] lamps [%i] ok [%i] torches [%i] ok [%i] highway columns [%i]",
        towns_count, homes, doors, beds, tables, lamps, lamps_ok, torches, torches_ok, highway_columns);
    zox_tst_check(tables == homes, "[%i] of [%i] homes have no table with a lamp or plant at their bed's foot", homes - tables, homes);
    zox_tst_check(homes > 0, "no homes drawn at full detail near the player");
    zox_tst_check(doors == homes, "[%i] of [%i] homes have no door in their doorway", homes - doors, homes);
    zox_tst_check(beds == homes, "[%i] of [%i] homes have no bed", homes - beds, homes);
    zox_tst_check(lamps + torches > 0, "no street lamps or torches drawn at full detail");
    zox_tst_check(lamps_ok == lamps, "[%i] of [%i] street lamps aren't a lamp with two fillers", lamps - lamps_ok, lamps);
    zox_tst_check(torches_ok == torches, "[%i] of [%i] village torches aren't on their ground", torches - torches_ok, torches);
}

// tst: highways, the highways round the player (fun/highways.c) reach its region's towns and go round them
//  - worked out as tunks do over a box round the player (highways_in_box), its regions' towns placed
//  - each town in the player's region has a highway from its gate
//  - along each segment a block at a time: none inside a town's walls (their curve) or a mountain (the region's
//    circles; a town's link may, if no other line is clear)
//  - its drawn tunks at full detail mark each column on a highway's middle line (worked out again per tunk)
//  - run: bash bsh/tst.sh highways
byte zox_tst_highways_ready(ecs* world) {
    if (!zox_tst_player_spawn_ready(world)) {
        return 0;
    }
    zox_tst_waiting = "the player's region's towns";
    const entity region = zox_tst_player_region(world);
    return zox_valid(region) && !zox_has(region, Generating);
}

void zox_tst_highways_check(ecs* world) {
    const entity region = zox_tst_player_region(world);
    const entity terrain = zox_get_parent(world, region);
    Highways h;
    highways_begin(&h, world, terrain, zox_getv(region, BlockPosition2));
    const int2 start = zox_getv(region, BlockPosition2), size = zox_getv(region, BlockSize2);
    int2 ends[1024];
    const int count = highways_in_box(&h, start, int2_add(start, int2_sub(size, int2_one)), ends, 1024);
    entity towns[zox_children_capacity];
    const uint towns_count = zox_get_children_by_id(world, region, towns, zox_children_capacity, zox_id(Town));
    int linked = 0, through_towns = 0, through_mountains = 0;
    entity zones[zox_children_capacity];
    const uint zones_count = zox_get_children_by_id(world, region, zones, zox_children_capacity, zox_id(PlacementZone));
    for (uint t = 0; t < towns_count; t++) {
        const int2 gate_out = int2_add(town_gate_point(world, towns[t]), build_turn(zox_getv(towns[t], TownGateSide), 0, 1));
        byte found = 0;
        for (int i = 0; i < count && !found; i++) {
            found = int2_equals(ends[i], gate_out);
        }
        linked += found;
    }
    for (int i = 0; i + 1 < count; i += 2) {
        const int2 a = ends[i], b = ends[i + 1];
        const int steps = int_max(abs(b.x - a.x), abs(b.y - a.y));
        // a town's link may cross a mountain if no other line is clear (highway_town_link): mountains checked on the
        //  lattice's links
        byte town_link = 0;
        for (byte r = 0; r < h.regions_count && !town_link; r++) {
            for (byte k = 0; k < h.regions[r].count && !town_link; k++) {
                town_link = int2_equals(a, h.regions[r].towns[k].out) || int2_equals(b, h.regions[r].towns[k].out);
            }
        }
        for (int k = 0; k <= steps; k++) {
            const float f = steps ? (float) k / steps : 0;
            const int2 g = { (int) roundf(a.x + (b.x - a.x) * f), (int) roundf(a.y + (b.y - a.y) * f) };
            for (uint t = 0; t < towns_count; t++) {
                const TownShape shape = town_shape_of(world, towns[t]);
                through_towns += town_shape_depth(&shape, g) >= 0;
            }
            for (uint z = 0; z < zones_count && !town_link; z++) {
                if (!zox_has(zones[z], Radius)) {
                    continue;
                }
                const int2 c = zox_getv(zones[z], BlockPosition2);
                const int r = zox_getv(zones[z], Radius);
                through_mountains += (g.x - c.x) * (g.x - c.x) + (g.y - c.y) * (g.y - c.y) < r * r;
            }
        }
    }
    // drawn tunks at full detail: each column on a highway's middle line is marked (highway, or a town's)
    int columns = 0, missing = 0;
    iter it2 = zox_children(world, local_terrain);
    while (zox_children_next(it2)) {
        for (int i = 0; i < it2.count; i++) {
            const entity tunk = it2.entities[i];
            RegionTunk rt;
            if (!zox_has(tunk, TownMap) || !zox_has(tunk, TunkPosition) || zox_has(tunk, Generating) ||
                !region_tunk_begin(world, tunk, zox_getv(tunk, TunkLod), zox_getv(tunk, TunkPosition), &rt) ||
                rt.depth_difference != 1 || !made_TownMap(zox_get(tunk, TownMap), zox_getv(tunk, TunkLod))) {
                continue;
            }
            const TownMap* map = zox_get(tunk, TownMap);
            Highways th;
            highways_begin(&th, world, terrain, rt.global_start);
            int2 tunk_ends[64];
            const int tunk_count = highways_in_box(&th, rt.global_start, int2_add(rt.global_start, int2_single(rt.length - 1)), tunk_ends, 64);
            for (int e2 = 0; e2 + 1 < tunk_count; e2 += 2) {
                const int2 a = tunk_ends[e2], b = tunk_ends[e2 + 1];
                const int steps = int_max(abs(b.x - a.x), abs(b.y - a.y));
                for (int k = 0; k <= steps; k++) {
                    const float f = steps ? (float) k / steps : 0;
                    const int2 p = int2_sub((int2) { (int) roundf(a.x + (b.x - a.x) * f), (int) roundf(a.y + (b.y - a.y) * f) }, rt.global_start);
                    if (p.x < 0 || p.y < 0 || p.x >= rt.length || p.y >= rt.length) {
                        continue;
                    }
                    const byte v = getv_TownMap(map, zox_getv(tunk, TunkLod), (byte2) { p.x, p.y });
                    columns += v == zox_town_type_highway;
                    missing += v == zox_town_type_none;
                }
            }
        }
    }
    zox_log("[tst] [metric] highways towns [%i] linked [%i] segments [%i] blocks through towns [%i] mountains [%i] columns drawn [%i] missing [%i]",
        towns_count, linked, count / 2, through_towns, through_mountains, columns, missing);
    zox_tst_check(count >= 2, "no highways in the player's region");
    zox_tst_check(linked == (int) towns_count, "[%i] of [%i] towns have no highway from their gate", towns_count - linked, towns_count);
    zox_tst_check(!through_towns, "[%i] highway blocks inside towns", through_towns);
    zox_tst_check(!through_mountains, "[%i] highway blocks inside mountains", through_mountains);
    zox_tst_check(!missing, "[%i] columns on highways' middle lines aren't drawn", missing);
}
