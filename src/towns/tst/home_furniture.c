// tst: home_furniture, a home's furniture, levels and windows as built (build_home, towns/fun/home.c), pure, no entities
//  - homes of one and two levels, facing each way: a table beside each bed's head with a table lamp on it, a window
//    at eye height in its left and back walls on each level
//  - two levels (house and tower): an upper floor with a lamp, its stairwell lit (a window, a lamp), stairs up its
//    right wall a block up and on each, the last step level with that floor, room over each step to walk up, the air
//    from inside its door reaching its upper room (not sealed), each step turned so its high half is toward the next
//    (the flight climbs to its back) in every facing
//  - run: bash bsh/tst.sh home_furniture
#define zox_tst_hf_wall 1
#define zox_tst_hf_floor 2
#define zox_tst_hf_bed 4
#define zox_tst_hf_filler 5
#define zox_tst_hf_table 6
#define zox_tst_hf_lamp 7
#define zox_tst_hf_stairs 8
#define zox_tst_hf_window 9

byte zox_tst_home_furniture_ready(ecs* world) {
    (void) world;
    return 1;
}

// the block built at a world block: its pieces over its boxes, -1 if nothing
static inline int zox_tst_hf_at(const Building* b, int3 g) {
    for (int i = b->pieces_count - 1; i >= 0; i--) {
        if (int3_equals(b->pieces[i].at, g)) {
            return b->pieces[i].block;
        }
    }
    return zox_tst_build_at(b, g);
}

// the block data of a piece at a world block, 0 if none
static inline byte zox_tst_hf_data(const Building* b, int3 g) {
    for (int i = b->pieces_count - 1; i >= 0; i--) {
        if (int3_equals(b->pieces[i].at, g)) {
            return b->pieces[i].data;
        }
    }
    return 0;
}

// a point in a home's frame to the world
static inline int3 zox_tst_hf_world(const TownHome* h, int x, int y, int z) {
    const int2 p = build_turn(h->facing, x, z);
    return (int3) { h->center.x + p.x, h->floor + y, h->center.y + p.y };
}

static inline int zox_tst_hf_local(const Building* b, const TownHome* h, int x, int y, int z) {
    return zox_tst_hf_at(b, zox_tst_hf_world(h, x, y, z));
}

// air (nothing, or a carved box) from inside its door reaches its upper room, 6 ways a block, inside its walls
static inline byte zox_tst_hf_reaches(const Building* b, const TownHome* h, int x, int z) {
    const int w = 2 * x + 1, d = 2 * z + 1, tall = h->height;
    byte seen[w * tall * d];
    memset(seen, 0, sizeof(seen));
    int3 queue[w * tall * d];
    int head = 0, count = 0;
    queue[count++] = (int3) { 0, 2, z - 1 };
    seen[(z - 1 + z) * w * tall + 2 * w + x] = 1;
    const int3 ways[6] = { { 1, 0, 0 }, { -1, 0, 0 }, { 0, 1, 0 }, { 0, -1, 0 }, { 0, 0, 1 }, { 0, 0, -1 } };
    while (head < count) {
        const int3 c = queue[head++];
        if (c.y == 2 + home_level_height && c.x == 0 && c.z == 0) {
            return 1;
        }
        for (byte k = 0; k < 6; k++) {
            const int3 n = int3_add(c, ways[k]);
            if (abs(n.x) >= x || abs(n.z) >= z || n.y < 2 || n.y >= tall) {
                continue;
            }
            const int i = (n.z + z) * w * tall + n.y * w + n.x + x;
            if (seen[i] || zox_tst_hf_local(b, h, n.x, n.y, n.z) > 0) {
                continue;
            }
            seen[i] = 1;
            queue[count++] = n;
        }
    }
    return 0;
}

void zox_tst_home_furniture_check(ecs* world) {
    (void) world;
    const HomeBlocks blocks = { .wall = zox_tst_hf_wall, .floor = zox_tst_hf_floor, .roof = 3, .bed = zox_tst_hf_bed,
        .filler = zox_tst_hf_filler, .door = 10, .door_filler = 11, .table = zox_tst_hf_table, .table_lamp = zox_tst_hf_lamp,
        .stairs = zox_tst_hf_stairs, .window = zox_tst_hf_window };
    int checked = 0, beds_wrong = 0, windows_wrong = 0, stairs_wrong = 0, floors_wrong = 0, sealed = 0, one_level_stairs = 0, unlit = 0,
        stairs_turned = 0, facings = 0;
    for (byte levels = 1; levels <= 2; levels++) for (byte facing = 0; facing < 4; facing++) for (byte wide = 0; wide < 2; wide++) {
        const byte height = levels == 2 ? home_level_height * 2 + 2 : 6;
        const byte2 half_local = { wide ? 5 : 3, 4 };
        const byte2 half_world = facing & 1 ? (byte2) { half_local.y, half_local.x } : half_local;
        const TownHome h = { { 100, 100 }, half_world, levels == 2 ? 3 + wide : 1, 10, facing, height };
        const int2 half = home_half_local(&h);
        const int x = half.x, z = half.y;
        Building b;
        int3 glow;
        build_home(&b, &h, &blocks, &glow);
        checked++;
        zox_tst_check(home_levels(&h) == levels, "a home [%i] tall has [%i] levels, not [%i]", height, home_levels(&h), levels);
        // each bed: its base, a table at its foot, a lamp on that
        for (int side = -1; side <= (x >= home_two_beds ? 1 : -1); side += 2) {
            beds_wrong += zox_tst_hf_local(&b, &h, side * (x - 1), 2, -z + 1) != zox_tst_hf_bed ||
                zox_tst_hf_local(&b, &h, side * (x - 2), 2, -z + 1) != zox_tst_hf_filler ||
                zox_tst_hf_local(&b, &h, side * (x - 1), 2, -z + 2) != zox_tst_hf_table ||
                zox_tst_hf_local(&b, &h, side * (x - 1), 3, -z + 2) != zox_tst_hf_lamp;
        }
        // windows at eye height on each level, in its left and back walls, the walls round them
        for (byte l = 0; l < levels; l++) {
            const int y = 3 + l * home_level_height;
            windows_wrong += zox_tst_hf_local(&b, &h, -x, y, 0) != zox_tst_hf_window ||
                zox_tst_hf_local(&b, &h, 0, y, -z) != zox_tst_hf_window ||
                zox_tst_hf_local(&b, &h, -x, y + 1, 0) != (home_type(h.style)->wooden ? blocks.roof : zox_tst_hf_wall);
        }
        if (levels == 1) {
            for (int sx = -x; sx <= x; sx++) for (int sy = 2; sy < height; sy++) for (int sz = -z; sz <= z; sz++) {
                one_level_stairs += zox_tst_hf_local(&b, &h, sx, sy, sz) == zox_tst_hf_stairs;
            }
            continue;
        }
        // its upper floor, stairs up to it a block up and on each, the last level with it, room over each
        floors_wrong += zox_tst_hf_local(&b, &h, 0, 1 + home_level_height, 0) != zox_tst_hf_floor ||
            zox_tst_hf_local(&b, &h, -x + 1, 3 + home_level_height, -z + 1) != zox_tst_hf_lamp;
        for (int i = 0; i < home_stairs; i++) {
            stairs_wrong += zox_tst_hf_local(&b, &h, x - 1, 2 + i, z - 1 - i) != zox_tst_hf_stairs;
            // turned so its high step (its model's back, -z) is toward the next step up: the flight climbs to its back
            const int3 at = zox_tst_hf_world(&h, x - 1, 2 + i, z - 1 - i), up = zox_tst_hf_world(&h, x - 1, 3 + i, z - 2 - i);
            const int3 back = block_direction_offset(block_data_direction(zox_tst_hf_data(&b, at)), (int3) { 0, 0, -1 });
            stairs_turned += back.x != up.x - at.x || back.z != up.z - at.z;
            facings |= 1 << (h.facing & 3);
            for (int over = 1; over <= 2; over++) {
                stairs_wrong += zox_tst_hf_local(&b, &h, x - 1, 2 + i + over, z - 1 - i) > 0;
            }
        }
        stairs_wrong += zox_tst_hf_local(&b, &h, x - 1, 1 + home_level_height, z - 1 - home_stairs) != zox_tst_hf_floor;
        sealed += !zox_tst_hf_reaches(&b, &h, x, z);
        // its stairwell lit: house a window beside its stairs, tower a lamp at their top
        unlit += h.style == 3 ? zox_tst_hf_local(&b, &h, x, 4, z - 2) != zox_tst_hf_window :
            zox_tst_hf_local(&b, &h, x - 2, 2 + home_level_height, z - 1) != zox_tst_hf_lamp;
    }
    zox_log("[tst] [metric] home_furniture homes [%i] beds wrong [%i] windows wrong [%i] stairs wrong [%i] floors wrong [%i] sealed [%i]",
        checked, beds_wrong, windows_wrong, stairs_wrong, floors_wrong, sealed);
    zox_tst_check(!beds_wrong, "[%i] beds without a table at their head and a lamp on it", beds_wrong);
    zox_tst_check(!windows_wrong, "[%i] windows missing from their walls at eye height", windows_wrong);
    zox_tst_check(!one_level_stairs, "[%i] stairs in one level homes", one_level_stairs);
    zox_tst_check(!floors_wrong, "[%i] two level homes have no upper floor or no lamp on it", floors_wrong);
    zox_tst_check(!stairs_wrong, "[%i] stairs wrong: missing, or no room over a step", stairs_wrong);
    zox_tst_check(!stairs_turned && facings == 15, "[%i] stairs not climbing to their home's back, facings [%i] of 15",
        stairs_turned, facings);
    zox_tst_check(!unlit, "[%i] two level homes' stairwells have no window or lamp", unlit);
    zox_tst_check(!sealed, "[%i] two level homes' upper rooms not reached from inside their doors", sealed);
}
