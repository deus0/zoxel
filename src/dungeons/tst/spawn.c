// tst: dungeons_spawn, a region waiting on its dungeons places them (dungeons_spawn_system), then its population
//  - bare regions under a bare terrain, one seed: A at 0, B 1024 along, C with a town where A's first dungeon went,
//      D finished generating, E like A, deleted once its dungeons are in
//  - A: 1 to its seed's count of dungeons, none overlapping, its dungeons' work ended (GenerateDungeons gone)
//  - B: A's dungeons, moved with it (seeded by the region's seed, not its place or the frame)
//  - C: its dungeons avoid its town; D: untouched, no dungeons
//  - each of A's dungeons: its layout's rooms and corridors as its children (dungeon_layout from its seed and zone,
//      its floor under ground 0: a bare terrain has no heights, nor a shaft), spawned with it (there the frame its
//      region moves on), one entrance, each corridor linked to the two rooms it joins (RoomLinks), every room
//      reached from the entrance over those links, no octree on any
//  - E deleted: its dungeons and their rooms go with it
#define zox_tst_dungeons_seed 4321
enum { zox_tst_dungeons_a, zox_tst_dungeons_b, zox_tst_dungeons_c, zox_tst_dungeons_d, zox_tst_dungeons_count };
static entity zox_tst_dungeons_regions[zox_tst_dungeons_count];
static entity zox_tst_dungeons_e;               // deleted with its dungeons in
static entity zox_tst_dungeons_e_dungeon;       // one of its dungeons, and one of their rooms
static entity zox_tst_dungeons_e_room;
static const int2 zox_tst_dungeons_shift = { 1024, 0 };

// generating: from its dungeons on (its mountains and towns done), else done generating
static entity zox_tst_dungeons_region(ecs* world, entity terrain, int2 position, byte generating) {
    const entity e = zox_new();
    zox_add(e, Region);
    zox_set_parent(world, e, terrain);
    zox_setv(e, Seed, zox_tst_dungeons_seed);
    zox_setv(e, BlockPosition2, position);
    zox_setv(e, BlockSize2, int2_single(512));
    if (generating) {
        const entity done[] = { zox_id(GenerateMountains), zox_id(GenerateTowns) };
        zox_tst_region_generate(world, e, done, 2);
    }
    return e;
}

static byte zox_tst_dungeons_overlaps(const RegionZones* zones) {
    int overlaps = 0;
    for (int a = 0; a < zones->rects; a++) {
        for (int b = 0; b < a; b++) {
            const int2 p = zones->rect_positions[a], q = zones->rect_positions[b];
            const byte2 s = zones->rect_sizes[a], t = zones->rect_sizes[b];
            overlaps += abs(p.x - q.x) < (s.x + t.x) / 2 && abs(p.y - q.y) < (s.y + t.y) / 2;
        }
    }
    return overlaps;
}

static byte zox_tst_dungeons_spawn_ready(ecs* world) {
    entity* regions = zox_tst_dungeons_regions;
    if (!regions[0]) {
        const entity terrain = zox_new();
        regions[zox_tst_dungeons_a] = zox_tst_dungeons_region(world, terrain, int2_zero, 1);
        regions[zox_tst_dungeons_b] = zox_tst_dungeons_region(world, terrain, zox_tst_dungeons_shift, 1);
        regions[zox_tst_dungeons_d] = zox_tst_dungeons_region(world, terrain, int2_zero, 0);
        zox_tst_dungeons_e = zox_tst_dungeons_region(world, terrain, (int2) { 0, 2048 }, 1);
        return 0;
    }
    if (!zox_tst_dungeons_e_room) {
        // E's dungeons in (and their rooms, the same merge): one of each kept, E deleted
        entity dungeons[zox_children_capacity];
        if (!zox_get_children_by_id(world, zox_tst_dungeons_e, dungeons, zox_children_capacity, zox_id(Dungeon))) {
            return 0;
        }
        zox_tst_dungeons_e_dungeon = dungeons[0];
        zox_tst_dungeons_e_room = zox_get_child_by_id(world, dungeons[0], zox_id(DungeonRoom));
        zox_tst_check(zox_valid(zox_tst_dungeons_e_room), "E's dungeon came without its rooms");
        zox_delete(zox_tst_dungeons_e);
        return 0;
    }
    if (!regions[zox_tst_dungeons_c]) {
        // C's town, where A's first dungeon went (C spawns a frame on: zones are its children)
        RegionZones a;
        region_zones_find(world, regions[zox_tst_dungeons_a], &a);
        zox_tst_check(a.rects, "A placed no dungeons");
        if (!a.rects) {
            return 1;
        }
        regions[zox_tst_dungeons_c] = zox_tst_dungeons_region(world, zox_get_parent(world, regions[0]), int2_zero, 1);
        const entity town = zox_new();
        zox_set_parent(world, town, regions[zox_tst_dungeons_c]);
        zox_add(town, PlacementZone);
        zox_setv(town, BlockPosition2, a.rect_positions[0]);
        zox_setv(town, ZoneSize, a.rect_sizes[0]);
        return 0;
    }
    return 1;
}

// a dungeon's children as its layout says, 0 if not (logs why)
static byte zox_tst_dungeons_layout_matches(ecs* world, entity dungeon) {
    DungeonLayout layout;
    const lint seed = zox_getv(dungeon, Seed);
    dungeon_layout(&layout, seed, zox_getv(dungeon, BlockPosition2), zox_getv(dungeon, ZoneSize),
        dungeon_floor_level(seed, 0, INT_MIN / 2));
    dungeon_layout_roles(&layout, seed);
    entity parts[zox_children_capacity];
    const uint count = zox_get_children_by_id(world, dungeon, parts, zox_children_capacity, zox_id(BlockSize));
    if (count != (uint) (layout.rooms_count + layout.corridors_count)) {
        zox_log("[tst]   [%s] has [%i] parts, its layout [%i] rooms [%i] corridors", zox_getn(dungeon), count, layout.rooms_count, layout.corridors_count);
        return 0;
    }
    entity entrance = 0;
    int entrances = 0, rooms = 0, unmatched = 0, bad_links = 0, octrees = 0, bad_roles = 0;
    // its chests, each its layout's at its block, its direction
    entity chests[zox_children_capacity];
    const uint chests_count = zox_get_children_by_id(world, dungeon, chests, zox_children_capacity, zox_id(DungeonChest));
    int chests_matched = 0;
    for (uint i = 0; i < chests_count; i++) {
        for (byte c = 0; c < layout.chests_count; c++) {
            chests_matched += int3_equals(zox_getv(chests[i], BlockPosition), layout.chests[c].at) &&
                zox_getv(chests[i], DungeonChest) == layout.chests[c].direction;
        }
    }
    if (chests_count != layout.chests_count || chests_matched != (int) chests_count) {
        zox_log("[tst]   [%s] has [%i] chests ([%i] matched), its layout [%i]", zox_getn(dungeon), chests_count, chests_matched,
            layout.chests_count);
        return 0;
    }
    for (uint i = 0; i < count; i++) {
        const entity e = parts[i];
        const DungeonBox box = { zox_getv(e, BlockPosition), zox_getv(e, BlockSize) };
        octrees += zox_has(e, VoxelNode);
        byte found = 0;
        if (zox_has(e, DungeonRoom)) {
            rooms++;
            for (byte r = 0; r < layout.rooms_count && !found; r++) {
                found = zox_tst_dungeon_box_equal(&box, &layout.rooms[r]);
                // its roles as its layout's room's
                if (found && ((zox_has(e, DungeonMonsters) ? zox_getv(e, DungeonMonsters) : 0) != layout.room_monsters[r] ||
                    zox_has(e, DungeonTreasure) != ((layout.room_roles[r] & dungeon_role_treasure) != 0))) {
                    bad_roles++;
                }
            }
            if (zox_has(e, DungeonEntrance)) {
                entrances++;
                entrance = e;
                found = found && zox_tst_dungeon_box_equal(&box, &layout.rooms[0]);
            }
        } else if (zox_has(e, DungeonCorridor)) {
            for (byte c = 0; c < layout.corridors_count && !found; c++) {
                found = zox_tst_dungeon_box_equal(&box, &layout.corridors[c]);
            }
            int links = 0;
            zox_each_link(world, e, RoomLinks, room) {
                links++;
                bad_links += !zox_has(room, DungeonRoom) || zox_get_parent(world, room) != dungeon;
            }
            bad_links += links != 2;
        }
        unmatched += !found;
    }
    // every room reached from the entrance over corridors' links
    entity reached[dungeon_rooms_max];
    int reached_count = 0;
    if (entrance) {
        reached[reached_count++] = entrance;
    }
    for (byte changed = 1; changed; ) {
        changed = 0;
        for (uint i = 0; i < count; i++) {
            if (!zox_has(parts[i], DungeonCorridor) || zox_get_links_count(world, parts[i], RoomLinks) != 2) {
                continue;
            }
            const entity a = zox_get_link_index(world, parts[i], RoomLinks, 0), b = zox_get_link_index(world, parts[i], RoomLinks, 1);
            byte has_a = 0, has_b = 0;
            for (int k = 0; k < reached_count; k++) {
                has_a |= reached[k] == a;
                has_b |= reached[k] == b;
            }
            if (has_a != has_b && reached_count < dungeon_rooms_max) {
                reached[reached_count++] = has_a ? b : a;
                changed = 1;
            }
        }
    }
    if (entrances != 1 || unmatched || bad_links || octrees || bad_roles || rooms != layout.rooms_count || reached_count != rooms) {
        zox_log("[tst]   [%s] entrances [%i] unmatched [%i] bad links [%i] octrees [%i] bad roles [%i] rooms [%i of %i] reached [%i]",
            zox_getn(dungeon), entrances, unmatched, bad_links, octrees, bad_roles, rooms, layout.rooms_count, reached_count);
        return 0;
    }
    return 1;
}

// An exit can leave its placement zone. Its outermost wall still reaches the chunk lookup.
static void zox_tst_dungeons_exit_bounds(ecs* world) {
    const entity region = zox_new();
    const entity dungeon = spawn_dungeon(world, prefab_dungeon, region, 0, int2_zero, (byte2) { 48, 48 });
    DungeonLayout layout = {
        .rooms = { { { -4, -2, -4 }, { 8, 5, 8 }, 3 } }, .rooms_count = 1, .wall = 3
    };
    const int ground = 28;
    zox_tst_check(dungeon_layout_stairs(&layout, 0, zox_tst_dungeon_flat, &ground), "no stairs in the bounds fixture");
    if (layout.exit_stairs) {
        spawn_dungeon_layout(world, dungeon, &layout);
        zox_tst_check(zox_get_child_by_id(world, dungeon, zox_id(DungeonStairLanding)) &&
            !zox_get_child_by_id(world, dungeon, zox_id(DungeonShaft)), "stairs did not spawn a landing");
        const DungeonBox* top = &layout.corridors[layout.exit_first + layout.exit_count - 1];
        const int3 edge = int3_add(dungeon_box_max(top), (int3) { 0, layout.wall, 0 });
        zox_tst_check(abs(edge.x) >= 24 || abs(edge.z) >= 24, "the bounds fixture's stairs stayed inside the zone");
        entity reached[zox_children_capacity];
        zox_tst_check(dungeons_reaching(world, region, edge, edge, reached) == 1 && reached[0] == dungeon,
            "the top stair's outer wall was culled");
        DungeonBox boxes[dungeon_chunk_boxes_max];
        zox_tst_check(dungeon_boxes_in(world, region, edge, edge, boxes, dungeon_chunk_boxes_max) == 1,
            "the top stair's outer wall was missing from the chunk's boxes");
        const int3 above = int3_add(edge, (int3) { 0, 1, 0 });
        zox_tst_check(!dungeons_reaching(world, region, above, above, reached), "the dungeon reached above its walls");
    }
    zox_delete(region);
}

static void zox_tst_dungeons_spawn_check(ecs* world) {
    zox_tst_dungeons_exit_bounds(world);
    RegionZones zones[zox_tst_dungeons_count];
    for (int i = 0; i < zox_tst_dungeons_count; i++) {
        region_zones_find(world, zox_tst_dungeons_regions[i], &zones[i]);
    }
    const RegionZones* a = &zones[zox_tst_dungeons_a];
    const int count = seed_range(zox_tst_dungeons_seed, 1, 9);
    zox_log("[tst] [metric] dungeons_spawn [%i] of [%i] placed, C [%i] with its town", a->rects, count, zones[zox_tst_dungeons_c].rects);
    zox_tst_check(a->rects >= 1 && a->rects <= count, "A placed [%i] dungeons, its seed's count is [%i]", a->rects, count);
    zox_tst_check(!zox_tst_dungeons_overlaps(a), "A's dungeons overlap");
    for (int i = 0; i < zox_tst_dungeons_d; i++) {
        zox_tst_check(!zox_has(zox_tst_dungeons_regions[i], GenerateDungeons),
            "region [%i] didn't end its dungeons' work", i);
    }
    const RegionZones* b = &zones[zox_tst_dungeons_b];
    byte moved = b->rects == a->rects;
    for (int j = 0; moved && j < a->rects; j++) {
        moved = int2_equals(b->rect_positions[j], int2_add(a->rect_positions[j], zox_tst_dungeons_shift)) &&
            b->rect_sizes[j].x == a->rect_sizes[j].x && b->rect_sizes[j].y == a->rect_sizes[j].y;
    }
    zox_tst_check(moved, "B's [%i] dungeons aren't A's [%i] moved with it", b->rects, a->rects);
    const RegionZones* c = &zones[zox_tst_dungeons_c];
    zox_tst_check(c->rects > 1, "C placed no dungeons beside its town");
    zox_tst_check(!zox_tst_dungeons_overlaps(c), "C's dungeons overlap its town or each other");
    zox_tst_check(!zox_has(zox_tst_dungeons_regions[zox_tst_dungeons_d], Generating),
        "D, finished generating, started again");
    zox_tst_check(!zones[zox_tst_dungeons_d].rects, "D, finished generating, placed [%i] dungeons", zones[zox_tst_dungeons_d].rects);
    entity dungeons[zox_children_capacity];
    const uint dungeons_count = zox_get_children_by_id(world, zox_tst_dungeons_regions[zox_tst_dungeons_a], dungeons, zox_children_capacity, zox_id(Dungeon));
    int matching = 0;
    for (uint i = 0; i < dungeons_count; i++) {
        matching += zox_tst_dungeons_layout_matches(world, dungeons[i]);
    }
    zox_tst_check(dungeons_count == (uint) a->rects && matching == (int) dungeons_count, "[%i] of A's [%i] dungeons have their layouts as children",
        matching, dungeons_count);
    // the antithesis: a dungeon with one room fewer doesn't match
    if (dungeons_count) {
        zox_delete(zox_get_child_by_id(world, dungeons[0], zox_id(DungeonRoom)));
        zox_tst_check(!zox_tst_dungeons_layout_matches(world, dungeons[0]), "a dungeon missing a room still matched its layout");
        // and one whose chest moved
        entity chest = 0;
        for (uint i = 0; i < dungeons_count && !chest; i++) {
            chest = zox_get_child_by_id(world, dungeons[i], zox_id(DungeonChest));
        }
        zox_tst_check(zox_valid(chest), "none of A's dungeons has a chest, no antithesis");
        if (zox_valid(chest)) {
            const entity owner = zox_get_parent(world, chest);
            zox_tst_check(zox_tst_dungeons_layout_matches(world, owner) || owner == dungeons[0], "a dungeon with a chest didn't match before");
            zox_setv(chest, BlockPosition, int3_add(zox_getv(chest, BlockPosition), int3_one));
            zox_tst_check(!zox_tst_dungeons_layout_matches(world, owner), "a dungeon whose chest moved still matched its layout");
        }
    }
    zox_tst_check(!zox_valid(zox_tst_dungeons_e) && !zox_valid(zox_tst_dungeons_e_dungeon) && !zox_valid(zox_tst_dungeons_e_room),
        "E deleted left its dungeon [%i] or its room [%i]", zox_valid(zox_tst_dungeons_e_dungeon), zox_valid(zox_tst_dungeons_e_room));
}

