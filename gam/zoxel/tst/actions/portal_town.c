// tst: portal_town, a new game's first city has a portal house, and it leads to another town
//  - the player put before it: the region it leads to is loaded for it (its scout), the pair linked, none of its land yet
//    but what the portal asks for
//  - it walks in and comes out in the other town's portal house, regions away, standing on its floor
//  - and back: that one leads to the first, its house's portal the same or made again meanwhile
//  - nobody by either, no scout's left
//  - a world whose first region has no town has nothing to test
//  - saves portal_town (its front), portal_town_in (by the portal) and portal_town_there.bmp
//  - run: bash bsh/tst.sh portal_town, then look at the three
#define zox_tst_ptown_none 100
int zox_tst_ptown_stage = 0, zox_tst_ptown_frames = 0;
double zox_tst_ptown_time = 0;
int2 zox_tst_ptown_home, zox_tst_ptown_there;    // the two regions
float3 zox_tst_ptown_first;                       // where it stood by the first

static void zox_tst_ptown_next(void) {
    zox_tst_ptown_stage++;
    zox_tst_ptown_time = zox_current_time;
}

static entity zox_tst_ptown_house(ecs* world, int2 region) {
    return region_portal_house(world, int2_hashmap_get(zox_get(local_terrain, RegionLinks)->value, region));
}

// a place in a house's frame, blocks out of its portal, a body's middle on its floor
static float3 zox_tst_ptown_before(ecs* world, entity house, float out, float high) {
    const TownHome h = town_home(world, house);
    const float scale = zox_getv(local_terrain, BlockScale);
    const float3 at = portal_house_point(h.center, h.floor, h.facing, scale);
    const int2 way = build_turn(h.facing, 0, 1);
    return (float3) { at.x + way.x * out * scale, (h.floor + 2) * scale + high, at.z + way.y * out * scale };
}

// the scouts there are, or a house's: another town's near can have its own
static int zox_tst_ptown_scouts(ecs* world, entity house) {
    int count = 0;
    zox_each_begin(PortalScout);
        count += !house || zox_get_parent(world, e) == house;
    zox_each_end();
    return count;
}

byte zox_tst_portal_town_ready(ecs* world) {
    if (!zox_tst_player_spawn_ready(world)) {
        return 0;
    }
    zox_tst_progress(zox_tst_ptown_stage * 10000 + zox_tst_ptown_frames++);
    const double t = zox_current_time - zox_tst_ptown_time;
    const entity character = zox_tst_player_character(world), terrain = local_terrain;
    const float high = zox_getv(character, Bounds3D).y;
    const float3 at = zox_getv(character, Position3D);
    const byte back = zox_tst_ptown_stage >= 4;
    const entity house = zox_tst_ptown_stage ? zox_tst_ptown_house(world, back ? zox_tst_ptown_there : zox_tst_ptown_home) : 0;
    const entity portal = zox_valid(house) ? zox_get_child_by_id(world, house, zox_id(Portal)) : 0;
    if (zox_tst_ptown_stage && zox_tst_ptown_stage < 6 && !zox_valid(portal)) {
        zox_tst_check(0, "stage [%i] its house [%i] has no portal", zox_tst_ptown_stage, zox_valid(house));
        return 1;
    }
    switch (zox_tst_ptown_stage) {
        case 0: {
            zox_tst_ptown_home = int2_zero;
            const entity first = zox_tst_ptown_house(world, int2_zero);
            const entity region = int2_hashmap_get(zox_get(terrain, RegionLinks)->value, int2_zero);
            if (!zox_valid(region) || !zox_get_child_by_id(world, region, zox_id(Town))) {
                // a few worlds' first region has no dry room for any (seed 8): nothing to walk through
                zox_log("[tst] portal_town: no town in the first region of this world");
                zox_tst_ptown_stage = zox_tst_ptown_none;
                return 1;
            }
            zox_tst_check(zox_valid(first), "the first city has no portal house");
            if (!zox_valid(first)) {
                return 1;
            }
            zox_tst_ptown_there = zox_getv(first, PortalRegion);
            zox_tst_ptown_next();
            return 0;
        }
        case 1:
        case 2: {
            // from outside its front, then close by
            const float3 stand = zox_tst_ptown_before(world, house, zox_tst_ptown_stage == 1 ? portal_house_size + 5 : 4, high + 0.05f);
            zox_tst_waiting = "its house and its other end";
            zox_tst_ptown_first = stand;
            zox_setv(character, Position3D, stand);
            zox_setv(character, Velocity3D, float3_zero);
            const byte faced = zox_tst_pw_face(world, character, zox_getv(portal, Position3D));
            const entity other = zox_get_link(world, portal, PortalLink);
            const byte whole = zox_valid(other) && zox_tst_pfar_ground(world, terrain, zox_getv(other, Position3D));
            if (t > 60) {
                zox_tst_check(0, "its other end linked [%i], its ground there [%i]", zox_valid(other), whole);
                return 1;
            }
            if (t < 3 || !whole || !faced || zox_tst_terrain_busy(world, terrain)) {
                return 0;
            }
            zox_tst_check(zox_tst_ptown_scouts(world, house) == 1, "it has [%i] scouts, not one", zox_tst_ptown_scouts(world, house));
            zox_tst_check(int2_equals(zox_getv(zox_get_parent(world, other), PortalRegion), zox_tst_ptown_home), "its other end leads somewhere else");
            zox_log("[tst] [metric] portal_town: region [%ix%i], [%.0f] metres off, open and its land there in [%.1fs]", zox_tst_ptown_there.x, zox_tst_ptown_there.y,
                float3_distance(at, zox_getv(other, Position3D)), t);
            zox_tst_pw_shoot(zox_tst_ptown_stage == 1 ? "portal_town.bmp" : "portal_town_in.bmp");
            zox_tst_ptown_next();
            return 0;
        }
        case 3:
        case 5: {
            zox_tst_waiting = "walking in";
            const entity other = zox_get_link(world, portal, PortalLink);
            if (t < 0.5) {
                return 0;   // its picture's taken
            }
            if (zox_valid(other) && float3_distance(at, zox_getv(other, Position3D)) < 2) {
                const quad3 out = portal_quad(world, other);
                zox_log("[tst] portal_town: %s, [%.2f] out of the portal", back ? "back" : "there", quad3_distance(&out, at));
                zox_setv(character, Velocity3D, float3_zero);
                zox_tst_ptown_next();
                return 0;
            }
            const float3 way = float3_normalize(float3_sub(zox_tst_ptown_before(world, house, 0, 0), zox_tst_ptown_before(world, house, 4, 0)));
            zox_setv(character, Velocity3D, ((float3) { way.x * 2, zox_getv(character, Velocity3D).y, way.z * 2 }));
            if (t > 20) {
                zox_tst_check(0, "it didn't go through, [%.2f %.2f %.2f] from it", at.x - zox_getv(portal, Position3D).x, at.y - zox_getv(portal, Position3D).y, at.z - zox_getv(portal, Position3D).z);
                return 1;
            }
            return 0;
        }
        case 4: {
            zox_tst_waiting = "standing in the other town, its land to come";
            const byte linked = zox_valid(zox_get_link(world, portal, PortalLink));
            if (t < 3 || ((!linked || zox_tst_terrain_busy(world, terrain)) && t < 60)) {
                return 0;
            }
            const float floor = (zox_getv(house, HomeFloor) + 2) * zox_getv(terrain, BlockScale);
            zox_tst_check(linked, "there, its way back is shut");
            zox_tst_check(zox_getv(character, Grounded) == ground_state_grounded && fabsf(at.y - high - floor) < 0.1f, "it isn't standing on that house's floor, [%.2f] off", at.y - high - floor);
            zox_tst_check(int2_equals(zox_getv(house, PortalRegion), zox_tst_ptown_home), "that house leads somewhere else");
            zox_tst_pw_shoot("portal_town_there.bmp");
            // at its portal, to walk back
            zox_setv(character, Position3D, zox_tst_ptown_before(world, house, 4, high + 0.05f));
            zox_tst_ptown_next();
            return 0;
        }
        case 6: {
            zox_tst_waiting = "nobody by either";
            const float off = town_portals_reach;    // each way, past where a scout stays
            zox_setv(character, Position3D, float3_add(zox_tst_ptown_first, (float3) { off, 0, off }));
            zox_setv(character, Velocity3D, float3_zero);
            if (zox_tst_ptown_scouts(world, zox_tst_ptown_house(world, zox_tst_ptown_home)) && t < 10) {
                return 0;
            }
            zox_tst_check(!zox_tst_ptown_scouts(world, zox_tst_ptown_house(world, zox_tst_ptown_home)), "[%i] scouts are left with nobody by", zox_tst_ptown_scouts(world, zox_tst_ptown_house(world, zox_tst_ptown_home)));
            zox_tst_ptown_next();
            return 1;
        }
    }
    return 1;
}

void zox_tst_portal_town_check(ecs* world) {
    (void) world;
    zox_tst_check(zox_tst_ptown_stage == 7 || zox_tst_ptown_stage == zox_tst_ptown_none, "it stopped at stage [%i]", zox_tst_ptown_stage);
}
