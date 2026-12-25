// Which towns' portals lead to each other (PortalRegion): a region's city or town to another's far off, from the seed
//  alone, so either end says the same of the other before it's made
//  - the world's in squares of regions (town_portals_side), those in groups (town_portals_group squares a side), its
//    middle in the middle of one of each. A group's squares are shuffled and paired, those with land before the sea's
//  - a square's cities and towns are shuffled too, cities first: its first leads to the first of the square it's with, its
//    second to the second. Those over, or all of them when the other's sea or wild, are paired with each other
//  - an odd one out has none. A village has one only where its region had no dry room for the city or town (sys/spawn.c)
typedef struct {
    int2 region;
    byte settled;
    uint order;
} PortalTown;

typedef struct {
    PortalTown towns[town_portals_square_most];
    int count;
} PortalSquare;

static inline int2 town_portals_square_at(int2 region) {
    const int half = town_portals_side / 2;
    return (int2) { floor_div(region.x + half, town_portals_side), floor_div(region.y + half, town_portals_side) };
}

// a square's lowest region
static inline int2 town_portals_square_first(int2 square) {
    return int2_sub(int2_scale1(square, town_portals_side), int2_single(town_portals_side / 2));
}

// is a square a good part land: enough to have towns
static byte town_portals_square_land(ecs* world, entity terrain, lint seed, int2 square) {
    byte2 grounds[town_portals_square_most];
    continent_area_read(world, terrain, seed, town_portals_square_first(square), town_portals_side, grounds, NULL);
    int land = 0;
    for (int i = 0; i < town_portals_square_most; i++) {
        land += grounds[i].x > continent_sea_level;
    }
    return land * 4 >= town_portals_square_most;
}

// the square a square is with
static int2 town_portals_square_other(ecs* world, entity terrain, lint seed, int2 square) {
    const int half = town_portals_group / 2, count = town_portals_group * town_portals_group;
    const int2 first = { floor_div(square.x + half, town_portals_group) * town_portals_group - half,
        floor_div(square.y + half, town_portals_group) * town_portals_group - half };
    int2 squares[town_portals_group * town_portals_group];
    uint orders[town_portals_group * town_portals_group];
    int at = 0;
    for (int k = 0; k < count; k++) {
        const int2 one = { first.x + k % town_portals_group, first.y + k / town_portals_group };
        // 31 bits of its place's, over all of the land's when it's sea
        const uint order = ((uint) position_seed2(seed + 8807, one) >> 1) | (town_portals_square_land(world, terrain, seed, one) ? 0 : 0x80000000u);
        int i = k;
        for (; i > 0 && order < orders[i - 1]; i--) {
            squares[i] = squares[i - 1];
            orders[i] = orders[i - 1];
        }
        squares[i] = one;
        orders[i] = order;
    }
    while (at < count && !int2_equals(squares[at], square)) {
        at++;
    }
    return squares[(at ^ 1) % count];
}

// comes a before b in their square
static inline byte portal_town_before(const PortalTown* a, const PortalTown* b) {
    return a->settled != b->settled ? a->settled > b->settled : a->order < b->order;
}

// a square's cities and towns, in the order they're paired
static void town_portals_square(ecs* world, entity terrain, lint seed, int2 square, PortalSquare* s) {
    const int side = town_portals_side + settled_around * 2;
    const int2 first = town_portals_square_first(square);
    float living[side * side];
    regions_living(world, terrain, seed, int2_sub(first, int2_single(settled_around)), side, living);
    s->count = 0;
    for (int y = 0; y < town_portals_side; y++) for (int x = 0; x < town_portals_side; x++) {
        const int2 at = { first.x + x, first.y + y }, inside = { x + settled_around, y + settled_around };
        if (living[inside.x + inside.y * side] < 0) {
            continue;   // sea
        }
        const PortalTown town = { at, region_settled_in(living, side, inside), (uint) position_seed2(seed + 4099, at) };
        if (town.settled < settled_town) {
            continue;
        }
        int i = s->count++;
        for (; i > 0 && portal_town_before(&town, &s->towns[i - 1]); i--) {
            s->towns[i] = s->towns[i - 1];
        }
        s->towns[i] = town;
    }
}

// what a square's town leads to, the other its square is with. NULL for the odd one out
static const PortalTown* town_portals_other(const PortalSquare* s, const PortalSquare* with, int i) {
    const int across = int_min(s->count, with->count);
    if (i < across) {
        return &with->towns[i];
    }
    const int beside = ((i - across) ^ 1) + across;
    return beside < s->count ? &s->towns[beside] : NULL;
}

// the region a region's city or town has a portal to, 0 if it has none
static byte town_portals_pair(ecs* world, entity terrain, lint seed, int2 region, int2* other) {
    const int2 square = town_portals_square_at(region);
    PortalSquare s, with;
    town_portals_square(world, terrain, seed, square, &s);
    town_portals_square(world, terrain, seed, town_portals_square_other(world, terrain, seed, square), &with);
    for (int i = 0; i < s.count; i++) {
        if (int2_equals(s.towns[i].region, region)) {
            const PortalTown* to = town_portals_other(&s, &with, i);
            if (to) {
                *other = to->region;
            }
            return to != NULL;
        }
    }
    return 0;
}
