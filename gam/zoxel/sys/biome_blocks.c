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
        uint seed_shift = 3690;
        uint variant_shift = 369;
        uint seed_offset = seed_shift;
        lint sky_seed = seed->value + (seed_offset+=seed_shift);
        const entity realm = zox_get_link(world, e, RealmLink);
        sky->value = color_to_color_rgb(vary_color(realm_color(world, realm, (theme_pick) theme_pick_sky), sky_seed, 0.3f));
        lint dirt_seed = seed->value + (seed_offset+=seed_shift);
        color dirt_color = vary_color(realm_color(world, realm, (theme_pick) theme_pick_soil), dirt_seed, 0.4f);
        lint grass_seed = seed->value + (seed_offset+=seed_shift);
        color grass_color = vary_color(realm_color(world, realm, (theme_pick) theme_pick_grass), grass_seed, 0.4f);
        lint sand_seed = seed->value + (seed_offset+=seed_shift);
        color sand_color = vary_color(realm_color(world, realm, (theme_pick) theme_pick_sand), sand_seed, 0.4f);
        lint stone_seed = seed->value + (seed_offset+=seed_shift);
        // near grey, tinted a little by the realm's base (its soil) so each realm's stone differs
        const color stone_grey = realm_color(world, realm, (theme_pick) theme_pick_stone);
        color stone_color = vary_color(color_mix(stone_grey, realm_color(world, realm, (theme_pick) theme_pick_soil), 0.3f),
            stone_seed, 0.4f);
        lint wood_seed = seed->value + (seed_offset+=seed_shift);
        color wood_color = vary_color(realm_color(world, realm, (theme_pick) theme_pick_wood), wood_seed, 0.4f);
        lint road_seed = seed->value + (seed_offset+=seed_shift);
        color road_color = vary_color(realm_color(world, realm, (theme_pick) theme_pick_road), road_seed, 0.4f);
        lint flowers_seed = seed->value + (seed_offset+=seed_shift);
        color flowers_color = vary_color(realm_color(world, realm, (theme_pick) theme_pick_plant), flowers_seed, 0.4f);
        {
            entity model = spawn_model_soil(
                world,
                "dirt",
                e,
                dirt_seed,
                dirt_color,
                0.44f,
                block_graph_soil);
            entity block = spawn_realm_block_solid(
                world,
                prefab_block_baked,
                e,
                dirt_seed,
                "dirt",
                dirt_color,
                model,
                dbg_log);
            zox_add(block, BlockSoil);
            zox_setv(block, BlockCrumble, 70);  // of 255 cracked voxels fall away (sand most)
            link_hit_sound(world, block, e, &hit_sound_dirt);
            zox_setv(block, BlockHealth,
                ((float2) { 3, 6 }));
        }
        {
            entity model = spawn_model_soil(
                world,
                "sand",
                e,
                sand_seed,
                sand_color,
                0.14f,
                block_graph_sand);
            entity block = spawn_realm_block_solid(
                world,
                prefab_block_baked,
                e,
                sand_seed,
                "sand",
                sand_color,
                model,
                dbg_log);
            zox_add(block, BlockSand);
            zox_setv(block, BlockCrumble, 170);
            link_hit_sound(world, block, e, &hit_sound_sand);
            zox_setv(block, BlockHealth,
                ((float2) { 2, 4 }));
        }
        {
            entity model = spawn_model_stone(
                world,
                e,
                stone_seed,
                stone_color);
            entity block = spawn_realm_block_solid(
                world,
                prefab_block_baked,
                e,
                stone_seed,
                "stone",
                stone_color,
                model,
                dbg_log);
            zox_add(block, BlockStone);
            zox_setv(block, BlockCrumble, 15);
            link_hit_sound(world, block, e, &hit_sound_stone);
            zox_setv(block, BlockHealth,
                     ((float2) { 8, 12 }));
        }
        {
            entity model = spawn_model_wood(
                world,
                e,
                wood_seed,
                wood_color);
            entity block = spawn_realm_block_solid(
                world,
                prefab_block_baked,
                e,
                wood_seed,
                "wood",
                wood_color,
                model,
                dbg_log);
            zox_add(block, BlockWood);
            zox_setv(block, BlockCrumble, 35);
            link_hit_sound(world, block, e, &hit_sound_wood);
            zox_setv(block, BlockHealth,
                ((float2) { 4, 8 }));
        }
        // Leaves, a tree's canopy: a dark noisy shade of the realm's plant colour
        //  (its seed from wood's, so the other blocks' seeds stay as they were)
        {
            const lint leaves_seed = wood_seed + 7771;
            // the realm's plant colour (grass's hue, darker): mixing grass with wood (across the wheel) greyed it
            const color leaves_color = vary_color(realm_color(world, realm, (theme_pick) theme_pick_plant), leaves_seed, 0.4f);
            entity model = spawn_model_soil(
                world,
                "leaves",
                e,
                leaves_seed,
                leaves_color,
                0.6f,
                block_graph_leaves);
            entity block = spawn_realm_block_solid(
                world,
                prefab_block_baked,
                e,
                leaves_seed,
                "leaves",
                leaves_color,
                model,
                dbg_log);
            zox_add(block, BlockLeaves);
            zox_setv(block, BlockCrumble, 110);
            link_hit_sound(world, block, e, &hit_sound_leaves);
            zox_setv(block, BlockHealth, ((float2) { 1, 2 }));
        }
        {
            // color road_color = color_mix(dirt_color, stone_color, 0.4f);
            entity model = spawn_model_road(
                world,
                e,
                road_seed,
                road_color);
            entity block = spawn_realm_block_solid(
                world,
                prefab_block_baked,
                e,
                road_seed,
                "road",
                road_color,
                model,
                dbg_log);
            zox_add(block, BlockRoad);
            zox_setv(block, BlockCrumble, 40);
            link_hit_sound(world, block, e, &hit_sound_road);
            zox_set(block, BlockHealth, { (float2) { 6, 10 } });
        }
        {
            entity model = spawn_model_soil_grass(
                world,
                e,
                grass_seed,
                dirt_color,
                grass_color,
                0.44f);
            entity block = spawn_realm_block_solid(
                world,
                prefab_block_baked,
                e,
                grass_seed,
                "soil_grass",
                grass_color,
                model,
                dbg_log);
            zox_add(block, BlockSoilGrass);
            zox_setv(block, BlockCrumble, 70);
            link_hit_sound(world, block, e, &hit_sound_dirt);
            zox_set(block, BlockHealth, { (float2) { 4, 8 } });
        }
        // Grass Model
        {
            byte max_depth = block_model_depth();
            color weed_color = color_mix(grass_color, stone_color, 0.8f);
            byte grass_color_mutation = 15;
            // create model group for grass
            entity model_group = zox_ins(world, prefab_model_group);
            zox_set_unique_name(model_group, "model_group_grass");
            zox_setv(model_group, MaxRenderDepth, max_depth);
            zox_set_parent(world, model_group, e);
            entity texture_vox = 0;
            for (int j = 0; j < grass_variants; j++) {
                lint variant_seed = grass_seed +
                    variant_shift * (j + 1);
                color variant_color = weed_color;
                srand(variant_seed);
                variant_color = color_mutate(variant_color, grass_color_mutation);
                entity model = spawn_model_grass(
                    world,
                    variant_seed,
                    max_depth,
                    variant_color);
                zox_set_parent(world, model, model_group);
                if (j == 0) {
                    texture_vox = model;
                }
            }
            entity block = spawn_realm_block_model(
                world,
                e,
                grass_seed,
                "grass",
                weed_color,
                0,
                max_depth,
                model_group,
                texture_vox,
                direction_front);
            zox_add(block, BlockGrass);
            link_hit_sound(world, block, e, &hit_sound_leaves);
            zox_setv(block, BlockLightPass, 1);
            zox_setv(block, BlockSound, 1);
        }
        // Dirt Piles on ground
        {
            byte max_depth = block_model_depth();
            entity model = spawn_model_lods_generated(
                world,
                e,
                "debris",
                block_graph_debris,
                dirt_color,
                max_depth,
                dirt_seed);
            entity texture_vox = model;
            entity block = spawn_realm_block_model(
                world,
                e,
                dirt_seed,
                "debris",
                dirt_color,
                0,
                max_depth,
                model,
                texture_vox,
                direction_up);
            zox_set(block, BlockLightPass, { 1 });
            link_hit_sound(world, block, e, &hit_sound_dirt);
        }
        // A noisey block
        {
            char* block_name = "decayed";
            byte max_depth = block_model_depth();
            entity model = spawn_model_lods_generated(
                world,
                e,
                block_name,
                block_graph_noisey,
                dirt_color,
                max_depth,
                dirt_seed);
            entity texture_model = model;
            const entity decayed = spawn_realm_block_model(
                world,
                e,
                dirt_seed,
                block_name,
                dirt_color,
                1,
                max_depth,
                model,
                texture_model,
                direction_front);
            link_hit_sound(world, decayed, e, &hit_sound_dirt);
        }
        // Biome Flora
        {
            char* block_name = "stalks";
            byte max_depth = block_model_depth();
            entity model = spawn_model_lods_generated(
                world,
                e,
                block_name,
                block_graph_flowers,
                flowers_color,
                max_depth,
                flowers_seed);
            // its petals' hue the realm's (the hue node, models/sys/block_patterns.c)
            zox_setv(model, SecondaryColor, vary_color(realm_color(world, realm, (theme_pick) theme_pick_petal),
                flowers_seed + 1, 0.4f));
            entity texture_model = model;
            entity block = spawn_realm_block_model(
                world,
                e,
                flowers_seed,
                block_name,
                flowers_color,
                0,
                max_depth,
                model,
                texture_model,
                direction_front);
            zox_add(block, BlockFlower);
            link_hit_sound(world, block, e, &hit_sound_leaves);
            zox_set(block, BlockLightPass, { 1 });
            zox_set(block, BlockSound, { 1 });
        }
        if (dbg_log) {
            zox_log("+ Biome [%s] Blocks", zox_get_name(e));
        }
    }
    zox_sys_on_end();
} zoxd_system(biome_blocks_system);
