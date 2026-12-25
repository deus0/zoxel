// NOTE: Returns 1 if successfully added a new position/size


// TODO: Add Region Position to Town Positions
#define town_dry_attempts 16        // places tried for a town on dry land
#define town_main_attempts 64       // for a region's city or town, the last half of them a town's size
#define town_dry_seed_shift 7919
#define town_wet_most 0.15f       // of a town's ground under water at most (any made most worlds townless)

typedef struct {
    byte2 sizes;        // blocks a side of its city or its town, the least and the most
    byte2 villages;     // how many, the last left out
} TownsPlan;
#define town_lone_chance 12         // one in this many wild regions has a village
static const TownsPlan towns_plans[] = {
    [settled_wild] = { { 64, 96 }, { 0, 1 } },
    [settled_village] = { { 64, 96 }, { 0, 3 } },
    [settled_town] = { { 96, 128 }, { 1, 3 } },
    [settled_city] = { { 128, 160 }, { 1, 4 } },
};

// A region's towns (GenerateTowns, its work as it starts generating: the observer below), after its mountains (its
//  query's !GenerateMountains): each a rect zone apart from them
void region_towns_system(iter* it) {
    zox_sys_on_begin();
    byte dbg_log = 0;
    uint max_attempts = 100;
    int seed_shift = 369;
    byte2 wall_height_range = (byte2) { 5, 12 };
    byte2 wall_thickness_range = (byte2) { 5, 12 };
    byte2 region_padding = byte2_single(8);
    byte2 town_padding = byte2_single(12);
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Seed);
    zox_sys_in(BlockPosition2);
    zox_sys_in(BlockSize2);
    zox_sys_out(GenerateCounter);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Seed, seed);
        zox_sys_i(BlockPosition2, block_position);
        zox_sys_i(BlockSize2, block_size);
        zox_sys_o(GenerateCounter, counter);
        entity terrain = zox_get_parent(world, e);
        if (!zox_valid(terrain)) {
            continue;
        }
        if (dbg_log) {
            zox_log("   - Region Position [%ix%i]",
                block_position->value.x,
                block_position->value.y);
        };
        // the region's placement zones (mountains, earlier towns), each town a rect apart from them (regions/fun/zones.c)
        RegionZones zones;
        region_zones_find(world, e, &zones);
        // the region's lakes too (heights/fun lakes), so no town stands in one (tst lakes)
        region_zones_add_lakes(world, terrain, block_position->value, block_size->value, &zones);
        // and on dry land: a place with ground under the sea or a lake is tried again elsewhere (next.md: towns stood
        //  in the sea, their homes over the water)
        TerrainHeights th;
        const byte has_heights = terrain_heights_begin(world, terrain, &th);
        // a city or a town first, then villages, by how settled it is (fun/settled.c)
        byte danger = 0;
        const byte settled = has_heights ? region_settled_at(world, terrain, th.seed, zox_getv(e, RegionPosition), &danger) : settled_city;
        zox_setv(e, RegionSettled, settled);
        zox_setv(e, RegionDanger, danger);
        const TownsPlan* plan = &towns_plans[settled];
        const byte first = settled >= settled_town || (settled == settled_wild && !seed_range(seed->value + seed_shift, 0, town_lone_chance));
        const byte spawn_count = first + seed_range(seed->value, plan->villages.x, plan->villages.y);
        const int sea = terrain_sea_height * render_distance_y;
        // its city's or town's portal, a village's if there was no room for that: the other end counts on one here
        byte portal_due = settled >= settled_town && has_heights && !zox_disable_homes;
        for (int j = 0; j < spawn_count; j++) {
            int2 town_position;
            byte2 town_size;
            byte placed = 0;
            const byte main = !j && settled >= settled_town;     // its city or town
            const int attempts = main ? town_main_attempts : town_dry_attempts;
            for (int k = 0; k < attempts && !placed; k++) {
                const byte2 sizes = !main ? towns_plans[settled_village].sizes :
                    k < attempts / 2 ? plan->sizes : towns_plans[settled_town].sizes;
                if (!region_zones_place_rect(&zones, seed->value + j * seed_shift + k * town_dry_seed_shift, block_position->value,
                    block_size->value, region_padding, byte2_single(sizes.x), byte2_single(sizes.y), town_padding, max_attempts,
                    &town_position, &town_size)) {
                    break;
                }
                // out at sea its middle says so, its columns not read
                placed = !has_heights || (terrain_land(&th, town_position) >= terrain_land_open_sea &&
                    terrain_rect_dry(&th, town_position, town_size, sea, town_wet_most));
                if (!placed) {
                    zones.rects--;  // not this one, its place freed
                }
            }
            if (!placed) {
                continue;
            }
            lint town_seed = position_seed2(seed->value, town_position);
            byte wall_height = seed_range(town_seed + seed_shift * 2, wall_height_range.x, wall_height_range.y);
            byte wall_thickness = seed_range(town_seed + seed_shift * 3, wall_thickness_range.x, wall_thickness_range.y);
            const entity town = spawn_town(world, prefab_town, e, town_seed, town_position, town_size, wall_height, wall_thickness);
            if (!main) {
                zox_add(town, Village);
            }
            int2 other;
            if (portal_due && town_portals_pair(world, terrain, th.seed, zox_getv(e, RegionPosition), &other)) {
                zox_setv(town, PortalRegion, other);
            }
            portal_due = 0;
            if (dbg_log) {
                zox_log(" + Town [%ix%i] Size [%ix%i]", town_position.x, town_position.y, town_size.x, town_size.y);
            }
        }
        generate_step_end(world, e, zox_id(GenerateTowns), counter);
    }
    zox_sys_on_end();
} zoxd_system(region_towns_system);

// a region starts generating (core Generating): its towns are work to do, once its mountains are placed
void region_towns_generate_event(iter* it) {
    generate_steps_begin(it, zox_id(GenerateTowns));
}
