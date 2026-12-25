// tst: town_portal_pairs, which regions' towns have portals to each other (fun/portal_pairs.c), from the seed alone
//  - 4 seeds, the regions of their middle squares: a pair says the same from both ends, both a city's or a town's, in
//    the same square or in the two that are paired; at most one in a square left out
//  - the first city, a new game's, always has one; a square with towns whose other has some leads there
//  - squares are paired both ways, never with themselves, within their group
//  - run: bash bsh/tst.sh town_portal_pairs
static byte zox_tst_town_portal_pairs_ready(ecs* world) {
    const int half = town_portals_side / 2;
    int pairs = 0, cities = 0, furthest = 0;
    double took = 0;
    int across = 0;
    for (int seed = 1; seed <= 4; seed++) {
        int alone = 0;
        for (int i = 0; i < 81; i++) {
            const int2 square = { i % 9 - 4, i / 9 - 4 }, with = town_portals_square_other(world, 0, seed, square);
            zox_tst_check(!int2_equals(with, square) && int2_equals(town_portals_square_other(world, 0, seed, with), square) &&
                abs(with.x - square.x) < town_portals_group && abs(with.y - square.y) < town_portals_group,
                "seed [%i] square [%ix%i] is with [%ix%i]", seed, square.x, square.y, with.x, with.y);
        }
        const int2 beyond = town_portals_square_other(world, 0, seed, int2_zero);
        PortalSquare far_square;
        town_portals_square(world, 0, seed, beyond, &far_square);
        int led = 0, here = 0;
        for (int y = -half; y < half; y++) for (int x = -half; x < half; x++) {
            const int2 region = { x, y };
            int2 other = region, back = region;
            byte danger;
            const byte settled = region_settled_at(world, 0, seed, region, &danger);
            const double start = get_time_ms();
            const byte paired = town_portals_pair(world, 0, seed, region, &other);
            took = fmax(took, get_time_ms() - start);
            zox_tst_check(!paired || settled >= settled_town, "seed [%i] region [%ix%i] has a portal and no town", seed, x, y);
            zox_tst_check(x || y || paired, "seed [%i]'s first city has no portal", seed);
            if (!paired) {
                alone += settled >= settled_town;
                continue;
            }
            const byte there = region_settled_at(world, 0, seed, other, &danger);
            zox_tst_check(town_portals_pair(world, 0, seed, other, &back) && int2_equals(back, region) && !int2_equals(other, region),
                "seed [%i] region [%ix%i] leads to [%ix%i], that to [%ix%i]", seed, x, y, other.x, other.y, back.x, back.y);
            const int2 square = town_portals_square_at(other);
            led += int2_equals(square, beyond);
            zox_tst_check(there >= settled_town && (int2_equals(square, int2_zero) || int2_equals(square, beyond)),
                "seed [%i] region [%ix%i] leads to [%ix%i], settled [%i]", seed, x, y, other.x, other.y, there);
            pairs++;
            cities += settled == settled_city && there == settled_city;
            furthest = int_max(furthest, int_max(abs(other.x - x), abs(other.y - y)));
            here++;
        }
        zox_tst_check(alone <= 1, "seed [%i] leaves [%i] towns out", seed, alone);
        zox_tst_check(led == int_min(here + alone, far_square.count), "seed [%i] [%i] of [%i] towns lead to the other square's [%i]", seed, led, here + alone, far_square.count);
        across += led;
    }
    zox_log("[tst] [metric] town_portal_pairs [%i] ends, [%i] of them city to city, [%i] far off, [%i] regions apart at most, [%.2f]ms to find one",
        pairs, cities, across, furthest, took);
    zox_tst_check(cities && across, "no cities joined, or none far off");
    return 1;
}

// tst: town_portal_house, the building as built (fun/portal_house.c), pure, no entities
//  - each way: its portal's on the inside of its back wall, facing its front: blocks behind all of it, none before it,
//    its foot on the floor
//  - its front's open as wide as three blocks, all the way to its portal, a roof over it, its sign on a wall
//  - run: bash bsh/tst.sh town_portal_house
void zox_tst_town_portal_house_check(ecs* world) {
    (void) world;
    const HomeBlocks blocks = { .wall = zox_tst_hf_wall, .floor = zox_tst_hf_floor, .roof = 3, .glow = 4, .filler = zox_tst_hf_filler, .sign = zox_tst_hs_sign };
    const float scale = 0.5f;
    for (byte facing = 0; facing < 4; facing++) {
        const byte half = portal_house_size / 2;
        const TownHome h = { { 100, -60 }, { half, half }, 0, 10, facing, portal_house_height, NULL, 1, 1 };
        Building b;
        build_portal_house(&b, &h, &blocks);
        const quad3 q = { portal_house_point(h.center, h.floor, facing, scale), portal_house_rotation(facing), float2_multiply_float(portal_door_size, 0.5f) };
        int gaps = 0, blocked = 0;
        for (int x = -4; x <= 4; x++) for (int y = -4; y <= 4; y++) {
            float3 p = { x * q.half.x * 0.24f, y * q.half.y * 0.24f, -scale * 0.5f };
            gaps += zox_tst_hf_at(&b, real_position_to_block_position(quad3_world(&q, p), scale)) <= 0;
            p.z = scale * 0.5f;
            blocked += zox_tst_hf_at(&b, real_position_to_block_position(quad3_world(&q, p), scale)) > 0;
        }
        zox_tst_check(!gaps && !blocked, "facing [%i] its portal has [%i] gaps behind it, [%i] blocks before it", facing, gaps, blocked);
        const float3 foot = quad3_world(&q, (float3) { 0, -q.half.y - 0.1f, scale * 0.5f });
        zox_tst_check(zox_tst_hf_at(&b, real_position_to_block_position(foot, scale)) == blocks.floor, "facing [%i] its portal isn't on the floor", facing);
        int shut = 0, open_roof = 0, signs = 0;
        for (int x = -1; x <= 1; x++) for (int z = -half + 1; z <= half; z++) {
            for (int y = 2; y < 6; y++) {
                shut += zox_tst_hf_local(&b, &h, x, y, z) > 0;
            }
            open_roof += zox_tst_hf_local(&b, &h, x, portal_house_height, z) <= 0;
        }
        for (int i = 0; i < b.pieces_count; i++) {
            signs += b.pieces[i].block == zox_tst_hs_sign && b.pieces[i].words;
        }
        zox_tst_check(!shut && !open_roof, "facing [%i] [%i] blocks are in the way in, [%i] of its roof open", facing, shut, open_roof);
        zox_tst_check(signs == 1 && zox_tst_hf_local(&b, &h, 2, 3, half) == blocks.wall, "facing [%i] it has [%i] signs", facing, signs);
        zox_tst_check(b.count < building_boxes_max, "it's [%i] boxes", b.count);
    }
}

// tst: town_portal_places, a portal house in towns of the sizes that have one, by the systems that place homes
//  - nearly every one has room for it: inside its walls, on no home, a road to its door, its portal in it
//  - a town with no region to lead to has none
//  - run: bash bsh/tst.sh town_portal_places
#define zox_tst_tpp_count 48
entity zox_tst_tpp_towns[zox_tst_tpp_count + 1];
int zox_tst_tpp_frames = 0;

byte zox_tst_town_portal_places_ready(ecs* world) {
    const entity terrain = zox_tst_world_ready(world);
    if (!terrain) {
        return 0;
    }
    if (!zox_tst_tpp_towns[0]) {
        const entity region = zox_tst_town_regions(world, terrain);
        for (int i = 0; i <= zox_tst_tpp_count; i++) {
            const lint seed = 977 + i * 7919;
            const byte side = seed_range(seed, towns_plans[settled_town].sizes.x, towns_plans[settled_town].sizes.y);
            zox_tst_tpp_towns[i] = spawn_town(world, prefab_town, region, seed, (int2) { 200 * (i % 7), 200 * (i / 7) }, (byte2) { side, side }, 8, seed_range(seed * 3, 5, 12));
            if (i < zox_tst_tpp_count) {
                zox_setv(zox_tst_tpp_towns[i], PortalRegion, ((int2) { 3, -2 }));
            }
        }
        return 0;
    }
    zox_tst_waiting = "the towns' homes and roads";
    byte busy = 0;
    for (int i = 0; i <= zox_tst_tpp_count; i++) {
        busy |= zox_getv(zox_tst_tpp_towns[i], GenerateTown) != 0;
    }
    zox_tst_progress(zox_tst_tpp_frames);
    return !busy || ++zox_tst_tpp_frames > 600;
}

void zox_tst_town_portal_places_check(ecs* world) {
    zox_tst_check(zox_tst_tpp_frames <= 600, "the towns never finished");
    int placed = 0, wrong = 0, overlaps = 0, outside = 0, off_road = 0, no_portal = 0;
    for (int i = 0; i < zox_tst_tpp_count; i++) {
        const entity town = zox_tst_tpp_towns[i], house = zox_get_child_by_id(world, town, zox_id(PortalHouse));
        if (!zox_valid(house)) {
            continue;
        }
        placed++;
        TownHome homes[town_homes_max];
        const byte count = town_buildings(world, town, homes, town_homes_max);
        const TownHome h = town_home(world, house);
        const TownShape shape = town_shape_of(world, town);
        wrong += !h.portal || zox_has(house, Home) || h.height != portal_house_height || h.half.x != portal_house_size / 2 ||
            !int2_equals(zox_getv(house, PortalRegion), ((int2) { 3, -2 })) || !homes[count - 1].portal;
        for (byte c = 0; c + 1 < count; c++) {
            overlaps += abs(homes[c].center.x - h.center.x) <= homes[c].half.x + h.half.x && abs(homes[c].center.y - h.center.y) <= homes[c].half.y + h.half.y;
        }
        for (byte c = 0; c < 4; c++) {
            outside += !town_inside(&shape, (int2) { h.center.x + (c & 1 ? 1 : -1) * h.half.x, h.center.y + (c & 2 ? 1 : -1) * h.half.y }, 0);
        }
        const int2 door = int2_add(h.center, build_turn(h.facing, 0, h.half.y + 1));
        off_road += !road_segments_at(zox_get(town, RoadSegments), door, town_road_half + 0.5f, NULL);
        const entity portal = zox_get_child_by_id(world, house, zox_id(Portal));
        no_portal += !zox_valid(portal) || !zox_valid(zox_get_link(world, portal, TerrainLink)) || zox_valid(zox_get_link(world, portal, PortalLink));
    }
    zox_log("[tst] [metric] town_portal_places [%i] of [%i] towns have room for one", placed, zox_tst_tpp_count);
    zox_tst_check(placed * 10 >= zox_tst_tpp_count * 9, "only [%i] of [%i] towns have one", placed, zox_tst_tpp_count);
    zox_tst_check(!wrong && !overlaps && !outside && !off_road && !no_portal, "[%i] aren't portal houses, [%i] are on homes, [%i] corners are in walls, [%i] have no road, [%i] no shut portal",
        wrong, overlaps, outside, off_road, no_portal);
    zox_tst_check(!zox_valid(zox_get_child_by_id(world, zox_tst_tpp_towns[zox_tst_tpp_count], zox_id(PortalHouse))), "a town that leads nowhere has one");
}

void zox_tsts_town_portals(ecs* world) {
    zox_tst_add("town_portal_pairs", zox_tst_town_portal_pairs_ready, NULL, 60);
    zox_tst_set_setup("town_portal_pairs", NULL, 1);
    zox_tst_add("town_portal_house", zox_tst_home_furniture_ready, zox_tst_town_portal_house_check, 30);
    zox_tst_set_setup("town_portal_house", NULL, 1);
    zox_tst_add("town_portal_places", zox_tst_town_portal_places_ready, zox_tst_town_portal_places_check, 60);
    zox_tst_set_setup("town_portal_places", NULL, 1);
}
