// TODO: Refactor these into Biomes from Terrain
// Blocks >> Chunks >> Biomes >> Terrain ?

void generate_colors(
    lint seed,
    Colors* colors,
    byte dbg_log)
{
    srand((uint) seed);
    // One random seed color, then the rest are related off it
    float3 dirt_hsv = (float3) {
        frand_range(0, 360),
        frand_range(18, 48),
        frand_range(10, 36)
    };
    // Grass: same family, more alive.
    float3 grass_hsv = hsv_shift(
        dirt_hsv,
        rand_range(0, 100) >= 50 ? frand_range(160, 200) : frand_range(-200, -160),
        // frand_range(115.0f, 235.0f),
        frand_range(8.0f, 25.0f),
        frand_range(18.0f, 42.0f)
    );
    // Sand: dirt warmed and bleached a bit
    float2 sand_shift = (float2) { 30, 60 };
    float3 sand_hsv = hsv_shift(
        dirt_hsv,
        rand_range(0, 100) >= 50 ? frand_range(sand_shift.x, sand_shift.y) : frand_range(-sand_shift.y, -sand_shift.x),
        frand_range(22.0f, 36.0f),
        frand_range(22.0f, 36.0f)
    );
    // Stone: the same note, stripped down and quiet.
    float3 stone_hsv = hsv_shift(
        dirt_hsv,
        frand_range(-35, 35),
        frand_range(-55.0f, -25.0f),
        frand_range(8.0f, 22.0f)
    );
    // Obsidian: opposite hue, low saturation, low value.
    float3 obsidian_hsv = hsv_shift(
        dirt_hsv,
        180.0f + frand_range(-25.0f, 25.0f),
        frand_range(-65.0f, -40.0f),
        frand_range(-35.0f, -18.0f)
    );
    // Sky: far away, softer, brighter, slightly displaced.
    float3 sky_hsv = hsv_shift(
        dirt_hsv,
        180.0f + frand_range(-45.0f, 45.0f),
        frand_range(-45.0f, -15.0f),
        frand_range(20.0f, 45.0f)
    );
    // Wood: dirt with a sunburn and a little age.
    float3 wood_hsv = hsv_shift(
        dirt_hsv,
        frand_range(8.0f, 28.0f),
        frand_range(-18.0f, 4.0f),
        frand_range(4.0f, 18.0f)
    );
    // Limit our value within a visually safe range
    // NOTE: too dark and we cannot see
    float vmin = 10;
    float vmax = 90;
    dirt_hsv.z = clampf(dirt_hsv.z, vmin, vmax);
    grass_hsv.z = clampf(grass_hsv.z, vmin, vmax);
    sand_hsv.z = clampf(sand_hsv.z, vmin, vmax);
    stone_hsv.z = clampf(stone_hsv.z, vmin, vmax);
    sky_hsv.z = clampf(sky_hsv.z, vmin, vmax);
    obsidian_hsv.z = clampf(obsidian_hsv.z, vmin, vmax);
    wood_hsv.z = clampf(wood_hsv.z, vmin, vmax);
    // Convert colors from hues
    color dirt_color = hsv_to_color(dirt_hsv);
    color grass_color = hsv_to_color(grass_hsv);
    color sand_color = hsv_to_color(sand_hsv);
    color stone_color = hsv_to_color(stone_hsv);
    color sky_color = hsv_to_color(sky_hsv);
    color obsidian_color = hsv_to_color(obsidian_hsv);
    color wood_color = hsv_to_color(wood_hsv);
    // add to our array
    byte i = 0;
    colors->value[i++] = sky_color;
    colors->value[i++] = obsidian_color;
    colors->value[i++] = dirt_color;
    colors->value[i++] = grass_color;
    colors->value[i++] = sand_color;
    colors->value[i++] = stone_color;
    colors->value[i++] = wood_color;
    // pick frequency now
    terrain_frequency = randf_range(0.003f, 0.019f);
    // BiomeData biome = pick_biome(seed);
    //terrain_frequency = biome.frequency;
    if (dbg_log) {
        zox_log(" - Dirt HSV [%.1fx%.1fx%.1f]", dirt_hsv.x, dirt_hsv.y, dirt_hsv.z);
        zox_log(" - Grass HSV [%.1fx%.1fx%.1f]", grass_hsv.x, grass_hsv.y, grass_hsv.z);
        zox_log(" - Sand HSV [%.1fx%.1fx%.1f]", sand_hsv.x, sand_hsv.y, sand_hsv.z);
        zox_log(" - Stone HSV [%.1fx%.1fx%.1f]", stone_hsv.x, stone_hsv.y, stone_hsv.z);
        zox_log(" - Wood HSV [%.1fx%.1fx%.1f]", wood_hsv.x, wood_hsv.y, wood_hsv.z);
    }
}

// TODO: Generate Block Seeds off Biome Seeds
// A biome will generate blocks
void biome_blocks_system(iter* it) {
    zox_sys_on_begin();
    byte dbg_log = 0;
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(Generate);
    zox_sys_in(Seed);
    zox_sys_out(BiomeSkyColor);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(Generate, generate);
        zox_sys_i(Seed, seed);
        zox_sys_o(BiomeSkyColor, sky);
        if (generate->value != zox_dirty_active) {
            continue;
        }
        // resize_Colors(colors, realm_colors_count);
        // generate_colors(seed->value, (colors), dbg_log);
        if (dbg_log) {
            zox_log("Generating blocks for biome [%s] - Seed [%lu]", zox_get_name(e), seed->value);
        }
        // TODO: Set Biome Sky Color here
        // byte j = 2;   // skip sky
        // each block's seed its own, from its biome's and its role (seed_of, doc/engine/seeds.md)
        lint sky_seed = seed_of(seed->value, "sky", 0);
        const entity realm = zox_get_link(world, e, RealmLink);
        sky->value = color_to_color_rgb(vary_color(realm_color(world, realm, (theme_pick) theme_pick_sky), sky_seed, 0.3f));
        // a block a file (blocks/ins), in this order, a new one last (realm.c)
        const lint s = seed->value;
        spawn_zoxel_block_dirt(world, e, realm, s);
        spawn_zoxel_block_sand(world, e, realm, s);
        spawn_zoxel_block_stone(world, e, realm, s);
        spawn_zoxel_block_wood(world, e, realm, s);
        spawn_zoxel_block_leaves(world, e, realm, s);
        spawn_zoxel_block_road(world, e, realm, s);
        spawn_zoxel_block_soil_grass(world, e, realm, s);
        spawn_zoxel_block_grass(world, e, realm, s);
        spawn_zoxel_block_debris(world, e, realm, s);
        spawn_zoxel_block_decayed(world, e, realm, s);
        spawn_zoxel_block_stalks(world, e, realm, s);
        spawn_zoxel_block_snow(world, e, realm, s);
        spawn_zoxel_block_gravel(world, e, realm, s);
        spawn_zoxel_block_clay(world, e, realm, s);
        spawn_zoxel_block_sandstone(world, e, realm, s);
        spawn_zoxel_block_basalt(world, e, realm, s);
        spawn_zoxel_block_mud(world, e, realm, s);
        spawn_zoxel_block_red_sand(world, e, realm, s);
        spawn_zoxel_block_ice(world, e, realm, s);
        spawn_zoxel_block_mossy_stone(world, e, realm, s);
        spawn_zoxel_block_limestone(world, e, realm, s);
        spawn_zoxel_block_peat(world, e, realm, s);
        spawn_zoxel_block_loam(world, e, realm, s);
        spawn_zoxel_block_slate(world, e, realm, s);
        spawn_zoxel_block_granite(world, e, realm, s);
        zox_add(realm, BlocksDirty);    // its blocks to the realm's, indexed (blocks/sys/indexes.c)
        if (dbg_log) {
            zox_log("+ Biome [%s] Blocks", zox_get_name(e));
        }
    }
    zox_sys_on_end();
} zoxd_system(biome_blocks_system);
