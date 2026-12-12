// tst: dungeon_layouts, a dungeon's graph from its seed (fun/layout.c), pure: no world
//  - 256 seeds, zones of the spawner's sizes (48 to 128), centres either side of 0 (negative blocks)
//  - the same seed lays the same layout; other seeds lay others (none of 64 the same as the first)
//  - every room reachable from the entrance; each corridor joins two rooms through both their walls, straight,
//    crossing no other room; rooms apart (their walls never touch); every box and its walls inside its zone
//  - a shaft: from the entrance up through the ground, only when the ground is over the entrance's ceiling
//  - roles (dungeon_layout_roles): the same each time, the rooms and corridors unchanged by them; the entrance holds
//    neither monsters nor treasure, the farthest room from it treasure; each monster room 1 to 4 monsters, more for
//    bigger floors; each treasure room one chest, on its floor against a wall, facing into it (its direction turning
//    +z there), it and the block in front clear of every corridor (the shaft too)
//  - each checker proven on a broken layout too (a corridor dropped, a room moved out, a corridor bent): the
//    antithesis, so a checker that passes anything fails the test

// a box and another, both grown by grow, overlap
static inline byte zox_tst_dungeon_touch(const DungeonBox* a, const DungeonBox* b, int grow) {
    return dungeon_box_overlaps(a, b->min, dungeon_box_max(b), grow);
}

static byte zox_tst_dungeon_connected(const DungeonLayout* l) {
    byte reached[dungeon_rooms_max] = { 0 };
    reached[0] = 1;
    for (byte changed = 1; changed; ) {
        changed = 0;
        for (byte i = 0; i < l->corridors_count; i++) {
            const byte a = l->corridor_from[i], b = l->corridor_to[i];
            if (b == dungeon_room_surface || reached[a] == reached[b]) {
                continue;
            }
            reached[a] = reached[b] = changed = 1;
        }
    }
    for (byte i = 0; i < l->rooms_count; i++) {
        if (!reached[i]) {
            return 0;
        }
    }
    return l->rooms_count > 0;
}

// the first corridor that doesn't join its rooms straight through their walls, or crosses another room, -1 if none
static int zox_tst_dungeon_bad_corridor(const DungeonLayout* l) {
    for (byte i = 0; i < l->corridors_count; i++) {
        const DungeonBox* c = &l->corridors[i];
        const byte a = l->corridor_from[i], b = l->corridor_to[i];
        if (a >= l->rooms_count || (b != dungeon_room_surface && (b >= l->rooms_count || a == b))) {
            return i;
        }
        if (b == dungeon_room_surface) {
            // a shaft: from the entrance, 2 x 2, from inside it upward
            if (a || c->size.x != 2 || c->size.z != 2 || !zox_tst_dungeon_touch(c, &l->rooms[0], 0) ||
                c->min.y != dungeon_box_max(&l->rooms[0]).y) {
                return i;
            }
            continue;
        }
        // straight: a corridor's width across, its height up from the floor, its length along x or z
        if (c->size.y != dungeon_corridor_height || c->min.y != l->rooms[a].min.y ||
            !(c->size.x == dungeon_corridor_width || c->size.z == dungeon_corridor_width)) {
            return i;
        }
        // through both rooms' walls: its inside reaches inside each
        if (!zox_tst_dungeon_touch(c, &l->rooms[a], 0) || !zox_tst_dungeon_touch(c, &l->rooms[b], 0)) {
            return i;
        }
        for (byte k = 0; k < l->rooms_count; k++) {
            if (k != a && k != b && zox_tst_dungeon_touch(c, &l->rooms[k], 1)) {
                return i;
            }
        }
    }
    return -1;
}

// rooms whose walls touch (or overlap), 0 if all apart
static int zox_tst_dungeon_rooms_touching(const DungeonLayout* l) {
    int touching = 0;
    for (byte a = 0; a < l->rooms_count; a++) {
        for (byte b = 0; b < a; b++) {
            touching += zox_tst_dungeon_touch(&l->rooms[a], &l->rooms[b], 2);  // a wall on or beside the other's
        }
    }
    return touching;
}

// every box's walls inside its zone (x and z)
static byte zox_tst_dungeon_inside(const DungeonLayout* l, int2 center, byte2 zone) {
    const int2 low = { center.x - zone.x / 2, center.y - zone.y / 2 };
    const int2 high = { low.x + zone.x - 1, low.y + zone.y - 1 };
    DungeonBox boxes[dungeon_rooms_max + dungeon_corridors_max];
    const int count = dungeon_layout_boxes(l, boxes);
    for (int i = 0; i < count; i++) {
        const int3 max = dungeon_box_max(&boxes[i]);
        if (boxes[i].min.x - 1 < low.x || boxes[i].min.z - 1 < low.y || max.x + 1 > high.x || max.z + 1 > high.y) {
            return 0;
        }
    }
    return 1;
}

// the first role or chest breaking its rules, -1 if none
static int zox_tst_dungeon_bad_roles(const DungeonLayout* l) {
    if (l->rooms_count && (l->room_roles[0] || l->room_monsters[0])) {
        return 0;
    }
    byte steps[dungeon_rooms_max];
    dungeon_room_steps(l, steps);
    byte farthest_steps = 0;
    for (byte i = 1; i < l->rooms_count; i++) {
        farthest_steps = steps[i] != 255 && steps[i] > farthest_steps ? steps[i] : farthest_steps;
    }
    byte farthest_treasure = l->rooms_count < 2;
    byte chests_in[dungeon_rooms_max] = { 0 };
    for (byte c = 0; c < l->chests_count; c++) {
        const DungeonChestSpot* chest = &l->chests[c];
        if (chest->room >= l->rooms_count) {
            return 1;
        }
        const DungeonBox* room = &l->rooms[chest->room];
        const int3 max = dungeon_box_max(room);
        if (!dungeon_box_has(room, chest->at) || chest->at.y != room->min.y) {
            return 2;
        }
        // facing in from the wall it's against: +z turned by its direction
        const int3 facing = block_direction_offset(chest->direction, (int3) { 0, 0, 1 });
        const int3 behind = int3_sub(chest->at, facing);
        const int3 front = int3_add(chest->at, facing);
        if (dungeon_box_has(room, behind) || !dungeon_box_has(room, front) ||
            (behind.x != room->min.x - 1 && behind.x != max.x + 1 && behind.z != room->min.z - 1 && behind.z != max.z + 1)) {
            return 3;
        }
        for (byte k = 0; k < l->corridors_count; k++) {
            if (dungeon_box_has(&l->corridors[k], chest->at) || dungeon_box_has(&l->corridors[k], front)) {
                return 4;
            }
        }
        chests_in[chest->room]++;
    }
    for (byte i = 1; i < l->rooms_count; i++) {
        const byte treasure = (l->room_roles[i] & dungeon_role_treasure) != 0;
        if (treasure != (chests_in[i] == 1) || chests_in[i] > 1) {
            return 5;
        }
        const byte monsters = (l->room_roles[i] & dungeon_role_monsters) != 0;
        if (monsters != (l->room_monsters[i] > 0) || l->room_monsters[i] > dungeon_monsters_max) {
            return 6;
        }
        farthest_treasure |= treasure && steps[i] == farthest_steps;
    }
    return farthest_treasure ? -1 : 7;
}

static byte zox_tst_dungeon_box_equal(const DungeonBox* a, const DungeonBox* b) {
    return int3_equals(a->min, b->min) && int3_equals(a->size, b->size);
}

static byte zox_tst_dungeon_equal(const DungeonLayout* a, const DungeonLayout* b) {
    if (a->rooms_count != b->rooms_count || a->corridors_count != b->corridors_count) {
        return 0;
    }
    for (byte i = 0; i < a->rooms_count; i++) {
        if (!zox_tst_dungeon_box_equal(&a->rooms[i], &b->rooms[i])) {
            return 0;
        }
    }
    for (byte i = 0; i < a->corridors_count; i++) {
        if (!zox_tst_dungeon_box_equal(&a->corridors[i], &b->corridors[i]) ||
            a->corridor_from[i] != b->corridor_from[i] || a->corridor_to[i] != b->corridor_to[i]) {
            return 0;
        }
    }
    return 1;
}

// a seed's zone and middle, the spawner's sizes, half the centres below 0
static inline void zox_tst_dungeon_zone(uint seed, int2* center, byte2* zone) {
    uint rng = seed_stream(seed, 7);
    *zone = (byte2) { seed_next_range(&rng, 48, 129), seed_next_range(&rng, 48, 129) };
    *center = (int2) { seed_next_range(&rng, -2000, 2000), seed_next_range(&rng, -2000, 2000) };
}

// grounds for stairs: flat at a height (context), and all under water
static int zox_tst_dungeon_flat(const void* context, int2 column) {
    (void) column;
    return *(const int*) context;
}

static int zox_tst_dungeon_wet(const void* context, int2 column) {
    (void) context;
    (void) column;
    return dungeon_no_surface;
}

// stairs out of 64 layouts under flat ground 20 over their floor: added, each step a block up and on from the last,
//  the top one stood over the ground, every step clear of the other boxes; none under water (the antithesis)
static void zox_tst_dungeon_stairs(void) {
    int missing = 0, bad = 0, wet = 0;
    for (uint seed = 1; seed <= 64; seed++) {
        DungeonLayout l;
        dungeon_layout(&l, seed, int2_zero, (byte2) { 96, 96 }, 0);
        const int ground = 20;
        DungeonLayout dry = l;
        if (!dungeon_layout_stairs(&dry, seed, zox_tst_dungeon_flat, &ground) || !dry.exit_stairs) {
            missing++;
            continue;
        }
        for (byte k = 0; k < dry.exit_count; k++) {
            const DungeonBox* step = &dry.corridors[dry.exit_first + k];
            bad += step->min.y != k || step->wall != dry.wall;
            if (k) {
                const DungeonBox* last = &dry.corridors[dry.exit_first + k - 1];
                bad += abs(step->min.x - last->min.x) + abs(step->min.z - last->min.z) != 1;
            }
            DungeonLayout others = l;
            bad += !dungeon_box_clear(&others, step, 0);
        }
        bad += dry.corridors[dry.exit_first + dry.exit_count - 1].min.y <= ground;
        DungeonLayout wet_layout = l;
        wet += dungeon_layout_stairs(&wet_layout, seed, zox_tst_dungeon_wet, NULL);
    }
    zox_log("[tst] [metric] dungeon stairs: [%i] of 64 layouts without, [%i] bad steps, [%i] under water", missing, bad, wet);
    zox_tst_check(missing < 16, "[%i] of 64 layouts found no stairs (a shaft then)", missing);
    zox_tst_check(!bad, "[%i] stairs steps wrong", bad);
    zox_tst_check(!wet, "[%i] stairs dug under water", wet);
}

void zox_tst_dungeon_layouts_check(ecs* world) {
    zox_tst_dungeon_stairs();
    (void) world;
    const int floor_y = -9;
    int roles_changed = 0, roles_unequal = 0, bad_roles = 0, chests = 0, monster_rooms = 0, monsters = 0;
    int unequal = 0, disconnected = 0, bad = 0, touching = 0, outside = 0, rooms = 0, loops = 0, most = 0;
    DungeonLayout a, b;
    for (uint seed = 1; seed <= 256; seed++) {
        int2 center;
        byte2 zone;
        zox_tst_dungeon_zone(seed, &center, &zone);
        dungeon_layout(&a, seed, center, zone, floor_y);
        dungeon_layout(&b, seed, center, zone, floor_y);
        unequal += !zox_tst_dungeon_equal(&a, &b);
        dungeon_layout_shaft(&a, floor_y + 30);
        b = a;
        dungeon_layout_roles(&a, seed);
        roles_changed += !zox_tst_dungeon_equal(&a, &b);
        dungeon_layout_roles(&b, seed);
        roles_unequal += memcmp(a.room_roles, b.room_roles, sizeof(a.room_roles)) || a.chests_count != b.chests_count ||
            memcmp(a.chests, b.chests, sizeof(DungeonChestSpot) * a.chests_count);
        bad_roles += zox_tst_dungeon_bad_roles(&a) >= 0;
        chests += a.chests_count;
        for (byte i = 0; i < a.rooms_count; i++) {
            monster_rooms += (a.room_roles[i] & dungeon_role_monsters) != 0;
            monsters += a.room_monsters[i];
        }
        disconnected += !zox_tst_dungeon_connected(&a);
        bad += zox_tst_dungeon_bad_corridor(&a) >= 0;
        touching += zox_tst_dungeon_rooms_touching(&a) > 0;
        outside += !zox_tst_dungeon_inside(&a, center, zone);
        rooms += a.rooms_count;
        most = int_max(most, a.rooms_count);
        loops += a.corridors_count - 1 - (a.rooms_count - 1);
    }
    zox_log("[tst] [metric] dungeon_layouts 256 seeds: rooms [%i] (most [%i]), loops [%i]", rooms, most, loops);
    zox_tst_check(!unequal, "[%i] seeds laid two different layouts", unequal);
    zox_tst_check(!disconnected, "[%i] layouts have rooms the entrance can't reach", disconnected);
    zox_tst_check(!bad, "[%i] layouts have a corridor not joining its rooms straight", bad);
    zox_tst_check(!touching, "[%i] layouts have rooms whose walls touch", touching);
    zox_tst_check(!outside, "[%i] layouts reach out of their zone", outside);
    zox_tst_check(loops > 0, "no layout has a loop");
    zox_log("[tst] [metric] dungeon_layouts roles: chests [%i], monster rooms [%i], monsters [%i]", chests, monster_rooms, monsters);
    zox_tst_check(!roles_changed, "[%i] layouts' rooms or corridors changed with their roles", roles_changed);
    zox_tst_check(!roles_unequal, "[%i] seeds gave different roles", roles_unequal);
    zox_tst_check(!bad_roles, "[%i] layouts break a role's rules", bad_roles);
    zox_tst_check(chests > 0 && monster_rooms > 0, "no chests [%i] or monster rooms [%i]", chests, monster_rooms);
    // other seeds, other layouts (the same zone)
    const int2 center = { -300, 140 };
    const byte2 zone = { 100, 100 };
    dungeon_layout(&a, 1000, center, zone, floor_y);
    int same = 0;
    for (uint seed = 1001; seed < 1065; seed++) {
        dungeon_layout(&b, seed, center, zone, floor_y);
        same += zox_tst_dungeon_equal(&a, &b);
    }
    zox_tst_check(!same, "[%i] of 64 other seeds laid seed 1000's layout", same);
    // a shaft only through ground over the entrance's ceiling
    const int top = dungeon_box_max(&a.rooms[0]).y;
    b = a;
    zox_tst_check(!dungeon_layout_shaft(&b, dungeon_no_surface) && !dungeon_layout_shaft(&b, top),
        "a shaft was dug with no ground over the entrance");
    zox_tst_check(dungeon_layout_shaft(&b, top + 10) && dungeon_box_max(&b.corridors[b.corridors_count - 1]).y == top + 11,
        "the shaft doesn't reach a block over the ground");
    // the antitheses: broken layouts each checker catches
    zox_tst_check(a.corridors_count && a.rooms_count > 1, "seed 1000 laid a single room, no antithesis");
    b = a;
    b.corridors_count--;
    while (b.corridors_count && zox_tst_dungeon_connected(&b)) {
        b.corridors_count--;    // past the loops, to a tree's corridor
    }
    zox_tst_check(!zox_tst_dungeon_connected(&b), "the connection check passed a layout with its corridors dropped");
    b = a;
    b.corridors[0].size.y = dungeon_corridor_height + 1;
    zox_tst_check(zox_tst_dungeon_bad_corridor(&b) == 0, "the corridor check passed a corridor taller than one");
    b = a;
    b.corridors[0].min.x += 40;
    b.corridors[0].min.z += 40;
    zox_tst_check(zox_tst_dungeon_bad_corridor(&b) == 0, "the corridor check passed a corridor reaching neither room");
    b = a;
    b.rooms[1] = b.rooms[0];
    b.rooms[1].min.x += b.rooms[0].size.x + 1;
    zox_tst_check(zox_tst_dungeon_rooms_touching(&b), "the apart check passed rooms with a shared wall");
    // roles' antitheses: monsters in the entrance, a chest in a corridor's way, a chest off its wall, treasure gone
    dungeon_layout_shaft(&a, floor_y + 30);
    dungeon_layout_roles(&a, 1000);
    zox_tst_check(zox_tst_dungeon_bad_roles(&a) < 0 && a.chests_count, "seed 1000's roles [%i] broken or no chest",
        zox_tst_dungeon_bad_roles(&a));
    b = a;
    b.room_roles[0] = dungeon_role_monsters;
    b.room_monsters[0] = 1;
    zox_tst_check(zox_tst_dungeon_bad_roles(&b) == 0, "the roles check passed monsters in the entrance");
    b = a;
    b.corridors[0].min = b.chests[0].at;
    b.corridors[0].size = int3_one;
    zox_tst_check(zox_tst_dungeon_bad_roles(&b) == 4, "the roles check passed a chest in a corridor's way");
    b = a;
    b.chests[0].direction = (b.chests[0].direction + 2) & 3;
    zox_tst_check(zox_tst_dungeon_bad_roles(&b) == 3, "the roles check passed a chest facing its wall");
    b = a;
    b.chests_count = 0;
    zox_tst_check(zox_tst_dungeon_bad_roles(&b) == 5, "the roles check passed a treasure room with no chest");
    b = a;
    b.rooms[0].min.x = center.x + zone.x / 2 - 2;
    zox_tst_check(!zox_tst_dungeon_inside(&b, center, zone), "the zone check passed a room over its zone's edge");
}
