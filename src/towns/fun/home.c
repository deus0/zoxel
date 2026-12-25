// Homes: one place for a home: its ground levelled with steps to its door (town_map_system), its blocks as boxes
//  (build_home, filled into chunks by town_walls_system)
//  - its ground: HomeFloor is the terrain at its middle - 1; its floor block is +1 and the door starts at +2. The
//    heightmap under it and a block round it include that floor block, with steps from its door to the natural ground
//  - it faces its door to its town's middle (HomeFacing), written in its own frame (fun/build.c): x across, z out of
//    its front
//  - its type (HomeStyle, home_types): its levels, its roof and its walls' blocks, from its seed (spawn_home)
//  - its roof: flat, or peaked (rising a block a column in from its long sides to a ridge, gable walls at its ends),
//    in its biome's wood, a glow stone set into its middle (lights inside, shows outside)
//  - a door in its doorway (a block wide, two tall), a bed in its back corner, a second in the other for a wide home,
//    a table at each bed's head with a lamp on it (pieces, fun/build.c: written with their block data like a placed
//    one, items/fun/multi_block.c)
//  - its levels: one, or two (HomeHeight home_level_height * 2 + 2, deep homes only): an upper floor, stairs up along
//    its right wall from its front to a hole in that floor, a table and lamp in its back left corner
//  - 0 to 3 blocks that smash (home_smash_max: crates, barrels, pots) along its side walls
//  - a sign with its name (ZoxName) hung outside by its door, at eye height
//  - windows at eye height on each level, in its left and back walls (their middles)
#define town_homes_max 64
#define home_door_width 2   // its steps and road, its doorway is a block wide
#define home_two_beds 4     // its half width (across) from which it has two beds
#define home_steps 6        // columns in front of its door stepping to the ground
#define home_level_height 4 // a level's floor to the next one's
#define home_stairs 4       // stairs to its upper floor, the last level with it

static inline byte home_floor_level(int ground) {
    return int_clamp(ground - 1, 0, 255);
}

typedef struct {
    int2 center;
    byte2 half;     // its size / 2 in the world (x, z), its walls at center +- half
    byte style;     // its type, home_types
    byte floor;
    byte facing;
    byte height;    // its walls, its roof on top
    const char* name;   // its ZoxName, on its sign, NULL for none
    uint seed;      // its Seed: its smashable blocks
    byte portal;    // it's a portal house, not a home (fun/portal_house.c)
} TownHome;

typedef struct {
    byte wall;
    byte floor;
    byte roof;      // its biome's wood
    byte glow;      // a glow stone in the roof, 0 for none
    byte door;      // its door, beds and their fillers (BlockDoor, BlockBed, BlockFiller), 0 for none
    byte bed;
    byte filler;
    byte door_filler;   // its door's, it stops light while it's shut (block_filler_voxel)
    byte table;         // beside its beds, a table lamp on it (BlockTable, BlockTableLamp), 0 for none
    byte table_lamp;
    byte pot_plant;     // on 1 in 5 homes' bedside tables, not a table lamp (BlockPotPlant), 0 for none
    byte stairs;        // to its upper floor (BlockStairs)
    byte window;        // in its walls (BlockWindow), 0 for none
    byte sign;          // by its door, its name on it (BlockSignMounted), 0 for none
    const byte* smash;  // blocks that smash (BlockSmash), smash_count kinds, up to smash_max of them in a home
    byte smash_count;
    byte smash_max;
} HomeBlocks;

// its stairwell's light (two levels): a window in the wall by its stairs, or a lamp at their top
#define home_stair_window 1
#define home_stair_lamp 2

// a kind of home: its levels, its roof, its walls in its biome's wood or bricks, its stairwell's light
typedef struct {
    const char* name;
    byte levels;
    byte peaked;
    byte wooden;
    byte stair_light;
} HomeType;

// one level types first: deep homes (a half depth of home_deep or more) pick any, the rest only those
#define home_types_count 5
#define home_types_one_level 3
#define home_deep 4
static const HomeType home_types[home_types_count] = {
    { "hut", 1, 0, 0, 0 },
    { "cottage", 1, 1, 0, 0 },
    { "cabin", 1, 1, 1, 0 },
    { "house", 2, 1, 0, home_stair_window },
    { "tower", 2, 0, 1, home_stair_lamp },
};

static inline const HomeType* home_type(byte style) {
    return &home_types[style < home_types_count ? style : 0];
}

// its type (HomeStyle) from its seed, those its depth fits
static inline byte home_type_for(lint seed, byte2 size, byte facing) {
    const int depth = (facing & 1 ? size.x : size.y) / 2;
    return (byte) ((seed / 7) % (depth >= home_deep ? home_types_count : home_types_one_level));
}

// its walls' height (HomeHeight): a level's, or two
static inline byte home_height_of(byte style) {
    return home_type(style)->levels > 1 ? home_level_height * 2 + 2 : 6;
}

// its levels, from its height: two for a two level home's, else one
static inline byte home_levels(const TownHome* h) {
    return h->height >= home_level_height * 2 + 2 ? 2 : 1;
}

static inline TownHome town_home(ecs* world, entity home) {
    const byte2 size = zox_getv(home, HomeSize);
    return (TownHome) { zox_getv(home, BlockPosition2), { size.x / 2, size.y / 2 }, zox_getv(home, HomeStyle),
        zox_getv(home, HomeFloor), zox_getv(home, HomeFacing), zox_getv(home, HomeHeight),
        zox_has(home, ZoxName) ? zox_get(home, ZoxName)->value : NULL, (uint) zox_getv(home, Seed), zox_has(home, PortalHouse) };
}

// a town's buildings, its homes then its portal house: how many
static inline byte town_buildings(ecs* world, entity town, TownHome* homes, byte most) {
    const entity kinds[2] = { zox_id(Home), zox_id(PortalHouse) };
    byte count = 0;
    for (byte k = 0; k < 2; k++) {
        entity children[zox_children_capacity];
        const uint found = zox_get_children_by_id(world, town, children, zox_children_capacity, kinds[k]);
        for (uint i = 0; i < found && count < most; i++) {
            homes[count++] = town_home(world, children[i]);
        }
    }
    return count;
}

// its half size in its own frame (x across, z out of its front)
static inline int2 home_half_local(const TownHome* h) {
    return h->facing & 1 ? (int2) { h->half.y, h->half.x } : (int2) { h->half.x, h->half.y };
}

// the column in front of a home's door, a step out on its steps
static inline int2 home_door_front(ecs* world, entity home) {
    const TownHome h = town_home(world, home);
    return int2_add(h.center, build_turn(h.facing, 0, home_half_local(&h).y + 2));
}

// beside the back-left bed, at its foot, its table at its head
static inline int3 home_bed_stand_block(const TownHome* h) {
    const int2 half = home_half_local(h);
    const int2 at = int2_add(h->center, build_turn(h->facing, -half.x + 2, -half.y + 2));
    return (int3) { at.x, h->floor + 2, at.y };
}

static inline float3 home_bed_respawn(ecs* world, entity home, float scale, float half_height) {
    const TownHome h = town_home(world, home);
    const int3 at = home_bed_stand_block(&h);
    return (float3) { (at.x + 0.5f) * scale, at.y * scale + half_height, (at.z + 0.5f) * scale };
}

// a player's home in a town, by their index: its homes in order, round again past the last (shared: how many had it
//  before them), 0 if it has none
static inline entity town_home_for(ecs* world, entity town, byte player_index, byte* shared) {
    entity homes[zox_children_capacity];
    const uint count = zox_get_children_by_id(world, town, homes, zox_children_capacity, zox_id(Home));
    *shared = count ? player_index / count : 0;
    return count ? homes[player_index % count] : 0;
}

// the homes of a chunk's region whose columns, or their signs a block out of them, cross the chunk (x from, to
//  inclusive, z too)
static inline byte town_homes_in(ecs* world, entity region, int2 from, int2 to, TownHome* homes) {
    byte count = 0;
    entity towns[zox_children_capacity];
    const uint towns_count = zox_valid(region) ? zox_get_children_by_id(world, region, towns, zox_children_capacity, zox_id(Town)) : 0;
    for (uint t = 0; t < towns_count; t++) {
        TownHome buildings[town_homes_max];
        const byte buildings_count = town_buildings(world, towns[t], buildings, town_homes_max);
        for (byte h = 0; h < buildings_count && count < town_homes_max; h++) {
            const TownHome home = buildings[h];
            if (home.center.x + home.half.x + 1 < from.x || home.center.x - home.half.x - 1 > to.x ||
                home.center.y + home.half.y + 1 < from.y || home.center.y - home.half.y - 1 > to.y) {
                continue;
            }
            homes[count++] = home;
        }
    }
    return count;
}

// its ground in a column: its floor under it and a block round it, steps in front of its door, -1 if it leaves it
//  - natural: the terrain's height there
static inline int home_ground_at(const TownHome* h, int2 g, int natural) {
    const int2 local = build_unturn(h->facing, int2_sub(g, h->center));
    const int2 half = home_half_local(h);
    const int floor = h->floor + 1;
    if (abs(local.x) <= half.x + 1 && abs(local.y) <= half.y + 1) {
        return floor;
    }
    const int out = local.y - half.y;
    if (abs(local.x) > home_door_width / 2 || out < 1 || out > home_steps) {
        return -1;
    }
    // a block a column towards the ground, from the margin (at its floor) outside its door
    const int step = out - 1;
    if (natural < floor - step) {
        return floor - step;
    }
    if (natural > floor + step) {
        return floor + step;
    }
    return natural;
}

// a single block piece (a table, its lamp, stairs, a window) at a point in its frame, its front (+z) to a way
static inline void build_single(Building* b, int3 at, int2 way, byte block, byte filler) {
    build_multi(b, at, int3_one, (int3) { 0, 0, 1 }, way, block, filler);
}

// its furniture: a bed along its back wall, its pillow at a side wall, a table beside its head with a lamp on it;
//  a second bed in the other corner for a wide home
static inline void build_home_beds(Building* b, int x, int z, const HomeBlocks* blocks, byte lamp) {
    for (int side = -1; side <= 1; side += 2) {
        if (side == 1 && x < home_two_beds) {
            break;
        }
        build_multi(b, (int3) { side * (x - 1), 2, -z + 1 }, (int3) { 2, 1, 1 }, (int3) { 1, 0, 0 }, (int2) { -side, 0 },
            blocks->bed, blocks->filler);
        build_single(b, (int3) { side * (x - 1), 2, -z + 2 }, (int2) { 0, 1 }, blocks->table, blocks->filler);
        build_single(b, (int3) { side * (x - 1), 3, -z + 2 }, (int2) { 0, 1 }, lamp, blocks->filler);
    }
}

// its upper floor over its first level, a hole over its stairs: up its right wall from its front, the last step in
//  that floor, a table with a lamp in its back left corner; its stairwell lit (a window beside its stairs, or a lamp
//  on the floor at their top)
static inline void build_home_upper(Building* b, int x, int z, byte stair_light, const HomeBlocks* blocks) {
    const int y = 1 + home_level_height;
    if (stair_light == home_stair_window) {
        build_single(b, (int3) { x, 4, z - 2 }, (int2) { 1, 0 }, blocks->window, blocks->filler);
    } else if (stair_light == home_stair_lamp) {
        build_single(b, (int3) { x - 2, y + 1, z - 1 }, (int2) { 0, 1 }, blocks->table_lamp, blocks->filler);
    }
    build_single(b, (int3) { -x + 1, y + 1, -z + 1 }, (int2) { 0, 1 }, blocks->table, blocks->filler);
    build_single(b, (int3) { -x + 1, y + 2, -z + 1 }, (int2) { 0, 1 }, blocks->table_lamp, blocks->filler);
    build_box(b, (int3) { -x + 1, y, -z + 1 }, (int3) { x - 1, y, z - 1 }, blocks->floor);
    build_box(b, (int3) { x - 1, y, z - home_stairs + 1 }, (int3) { x - 1, y, z - 1 }, 0);
    for (int i = 0; i < home_stairs; i++) {
        build_single(b, (int3) { x - 1, 2 + i, z - 1 - i }, (int2) { 0, 1 }, blocks->stairs, blocks->filler);
    }
}

// a window in its left and back walls' middles at eye height (its second block up) on each level, facing out
static inline void build_home_windows(Building* b, int x, int z, byte levels, const HomeBlocks* blocks) {
    for (byte l = 0; l < levels; l++) {
        const int y = 3 + l * home_level_height;
        build_single(b, (int3) { -x, y, 0 }, (int2) { -1, 0 }, blocks->window, blocks->filler);
        build_single(b, (int3) { 0, y, -z }, (int2) { 0, -1 }, blocks->window, blocks->filler);
    }
}

// its sign, hung outside at eye height x along its front, facing out: its name on it
static inline void build_home_sign(Building* b, int x, int z, const char* name, const HomeBlocks* blocks) {
    const byte before = b->pieces_count;
    if (name && name[0]) {
        build_single(b, (int3) { x, 3, z + 1 }, (int2) { 0, 1 }, blocks->sign, blocks->filler);
    }
    if (b->pieces_count > before) {
        b->pieces[before].words = name;
    }
}

// 0 to smash_max smashable blocks, picked by its seed, on its floor along its side walls: past its beds' tables, clear of
//  its middle column (from its door in), and of its stairs' side
static inline void build_home_smash(Building* b, const TownHome* h, int x, int z, const HomeBlocks* blocks) {
    if (!blocks->smash_count || !blocks->smash_max) {
        return;
    }
    uint state = seed_stream(h->seed, 0x534D);
    const int deep = 2 * z - 3, sides = home_levels(h) > 1 ? 1 : 2;     // spots along a wall
    int left = seed_next(&state) % (blocks->smash_max + 1);
    for (int spots = deep * sides, i = 0; i < deep * sides && left; i++, spots--) {
        // each spot as likely as the rest: as many as are left of those to look at
        if ((int) (seed_next(&state) % spots) >= left) {
            continue;
        }
        left--;
        const byte way = seed_next(&state) % 4;
        build_single(b, (int3) { (i / deep ? 1 : -1) * (x - 1), 2, -z + 3 + i % deep }, build_turn(way, 0, 1),
            blocks->smash[seed_next(&state) % blocks->smash_count], blocks->filler);
    }
}

// a home as boxes: its floor, walls, doorway, roof and glow stone, glow set to its glow stone (world blocks)
static inline void build_home(Building* b, const TownHome* h, const HomeBlocks* blocks, int3* glow) {
    *b = (Building) { .center = h->center, .facing = h->facing, .floor = h->floor };
    const int2 half = home_half_local(h);
    const int x = half.x, z = half.y, top = h->height;
    const HomeType* type = home_type(h->style);
    const byte wall = type->wooden ? blocks->roof : blocks->wall;
    // its floor, a block over its ground
    build_box(b, (int3) { -x, 1, -z }, (int3) { x, 1, z }, blocks->floor);
    // clear the room too: ground levelling leaves water over a floor below the sea (tst home_foundations)
    build_box(b, (int3) { -x + 1, 2, -z + 1 }, (int3) { x - 1, top - 1, z - 1 }, 0);
    // its walls
    build_box(b, (int3) { -x, 2, -z }, (int3) { x, top - 1, -z }, wall);
    build_box(b, (int3) { -x, 2, z }, (int3) { x, top - 1, z }, wall);
    build_box(b, (int3) { -x, 2, -z }, (int3) { -x, top - 1, z }, wall);
    build_box(b, (int3) { x, 2, -z }, (int3) { x, top - 1, z }, wall);
    // its doorway, in the middle of its front, a door in it: its face out, it swings in (its model's +z, inwards)
    build_box(b, (int3) { 0, 2, z }, (int3) { 0, 3, z }, 0);
    build_multi(b, (int3) { 0, 2, z }, (int3) { 1, 2, 1 }, (int3) { 0, 0, 1 }, (int2) { 0, -1 }, blocks->door, blocks->door_filler);
    // 1 in 5 homes (by its place) a pot plant on its bedside tables, not a lamp
    const byte potted = blocks->pot_plant && (uint) (h->center.x * 31 + h->center.y * 17) % 5 == 0;
    build_home_beds(b, x, z, blocks, potted ? blocks->pot_plant : blocks->table_lamp);
    if (home_levels(h) > 1) {
        build_home_upper(b, x, z, type->stair_light, blocks);
    }
    build_home_smash(b, h, x, z, blocks);
    build_home_windows(b, x, z, home_levels(h), blocks);
    build_home_sign(b, 1, z, h->name, blocks);     // beside its door
    // its roof: flat, or layers rising to a ridge along its longer side, gables filling its ends
    int rise = 0;
    if (!type->peaked) {
        build_box(b, (int3) { -x, top, -z }, (int3) { x, top, z }, blocks->roof);
    } else if (x >= z) {
        rise = z;
        for (int i = 0; i <= z; i++) {
            build_box(b, (int3) { -x, top + i, -z + i }, (int3) { x, top + i, -z + i }, blocks->roof);
            build_box(b, (int3) { -x, top + i, z - i }, (int3) { x, top + i, z - i }, blocks->roof);
            if (-z + i + 1 <= z - i - 1) {
                build_box(b, (int3) { -x, top + i, -z + i + 1 }, (int3) { -x, top + i, z - i - 1 }, wall);
                build_box(b, (int3) { x, top + i, -z + i + 1 }, (int3) { x, top + i, z - i - 1 }, wall);
            }
        }
    } else {
        rise = x;
        for (int i = 0; i <= x; i++) {
            build_box(b, (int3) { -x + i, top + i, -z }, (int3) { -x + i, top + i, z }, blocks->roof);
            build_box(b, (int3) { x - i, top + i, -z }, (int3) { x - i, top + i, z }, blocks->roof);
            if (-x + i + 1 <= x - i - 1) {
                build_box(b, (int3) { -x + i + 1, top + i, -z }, (int3) { x - i - 1, top + i, -z }, wall);
                build_box(b, (int3) { -x + i + 1, top + i, z }, (int3) { x - i - 1, top + i, z }, wall);
            }
        }
    }
    // its glow stone, set into the middle of its roof (lights the room under it, shows outside)
    *glow = (int3) { h->center.x, h->floor + top + rise, h->center.y };
    if (blocks->glow) {
        build_box(b, (int3) { 0, top + rise, 0 }, (int3) { 0, top + rise, 0 }, blocks->glow);
    }
}
