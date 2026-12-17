// an ore's colour: its rarity's in the realm's theme (rarity_color: each its own hue, rarer more vivid), a little
//  varied by its seed, so a realm's ores of a rarity are known by their colour
static inline color ore_color(ecs* world, entity realm, byte rarity, lint seed) {
    return vary_color(rarity_color(world, realm, rarity, color_white), seed, 0.35f);
}

// a home's single block model (a table, a lamp, stairs, a window), facing its placer, light passing it; a window's
//  glass see through (its palette's furniture_glass)
static inline entity spawn_home_block(ecs* world, entity realm, lint seed, const char* name, entity graph, color fill, entity tag) {
    const byte max_depth = block_model_depth();
    const entity model = spawn_model_lods_generated(world, realm, name, graph, fill, max_depth, seed);
    if (graph == block_graph_window) {
        const byte s = zox_block_material_solid, ids[furniture_colors] = { s, s, s, s, s, s, zox_block_material_liquid };
        const entity glass = spawn_vox_material_see_through(world, 0.35f);
        zox_set_parent(world, glass, model);    // goes with its model (it outlived its realm)
        set_new_vox_lods_materials(world, model, max_depth, ids, furniture_colors, glass, NULL);
    }
    const entity e = spawn_realm_block_model(world, realm, seed, name, fill, 1, max_depth, model, model, direction_front);
    zox_add_id(e, tag);
    zox_add(e, BlockFacing);
    zox_setv(e, BlockLightPass, 1);
    link_hit_sound(world, e, realm, &hit_sound_wood);
    return e;
}

// NOTE: Spawns Realm Specific Blocks (Global ones)
void blocks_realm_spawn_system(iter* it) {
    zox_sys_on_begin();
    byte dbg_log = 0;
    zox_sys_world();
    zox_sys_begin();
    zox_sys_in(GenerateRealm);
    zox_sys_in(Seed);
    // zox_sys_out(BlocksDirty);
    for (int i = 0; i < it->count; i++) {
        zox_sys_e();
        zox_sys_i(GenerateRealm, state);
        zox_sys_i(Seed, seed);
        // zox_sys_o(BlocksDirty, dirty);
        if (state->value != zox_generate_realm_blocks) {
            continue;
        }
        uint seed_shift = 3690;
        uint seed_offset = seed_shift * 100; // make sure different to biome seeds
        // Bottom of Realm
        {
            lint block_seed = seed->value + (seed_offset+=seed_shift);
            color block_color = realm_color(world, e, (theme_pick) theme_pick_obsidian);
            // color obsidian_color = color_grayscale(rand_range(15, 35));
            // entity e2 = spawn_block_stone(world, e, 226661, "obsidian", obsidian_color);
            entity model = spawn_model_stone(world, e, block_seed, block_color);
            entity e2 = spawn_realm_block_solid(
                world,
                prefab_block_baked,
                e,
                block_seed,
                "obsidian",
                block_color,
                model,
                dbg_log);
            zox_add(e2, BlockObsidian);
            link_hit_sound(world, e2, e, &hit_sound_stone);
            zox_add(e2, BlockInvinsible);
        }
        // Crafted Items
        {
            // Bricks for Homes
            lint block_seed = seed->value + (seed_offset+=seed_shift);
            color bricks_color = vary_color(realm_color(world, e, (theme_pick) theme_pick_brick), block_seed, 0.3f);
            color cracks_color = realm_color(world, e, (theme_pick) theme_pick_mortar);
            // color bricks_color = color_grayscale(rand_range(50, 90));
            entity model = spawn_model_bricks(
                world,
                e,
                block_seed,
                bricks_color,
                cracks_color);
            entity e2 = spawn_realm_block_solid(
                world,
                prefab_block_baked,
                e,
                block_seed,
                "bricks",
                bricks_color,
                model,
                dbg_log);
            // entity e2 = spawn_block_bricks(world, e, "bricks", bricks_color, 232323);
            zox_add(e2, BlockBricks);
            link_hit_sound(world, e2, e, &hit_sound_stone);
            zox_set(e2, BlockHealth, { (float2) { 10, 16 } });
        }
        // === File Blocks ===
        // Decor Blocks
        {
            // Flowers for Gardens
            entity model = string_hashmap_get(files_hashmap_voxes, new_string_data("flower"));
            if (model) {
                byte max_render_depth = block_depth;
                entity vox = model;
                entity e2 = spawn_realm_block_model(
                    world,
                    e,
                    123361,
                    "rose",
                    color_red,
                    0,
                    max_render_depth,
                    model,
                    vox,
                    direction_up);
                zox_setv(e2, BlockLightPass, 1);
                link_hit_sound(world, e2, e, &hit_sound_leaves);
            }
        }
        spawn_dungeon_blocks(world, e);
        // Glow Stone, on homes' roofs (towns/sys/walls.c), a warm light, last: blocks before it keep their indices
        {
            lint block_seed = seed->value + (seed_offset+=seed_shift);
            const color glow_color = realm_color(world, e, (theme_pick) theme_pick_glow);
            entity model = spawn_model_stone(world, e, block_seed, glow_color);
            entity e2 = spawn_realm_block_solid(world, prefab_block_baked, e, block_seed, "glow stone", glow_color, model, dbg_log);
            zox_add(e2, BlockGlowStone);
            zox_setv(e2, BlockGlow, 85);    // its faces 2x white (1 + 85 / 255 * 3): its pale stone past white (it blooms), its cracks show
            zox_setv(e2, BlockLight, 230);
            link_hit_sound(world, e2, e, &hit_sound_stone);
        }
        // Furniture: models bigger than a block (doc/plans/multi_block_vox.md), after the others: their indices stay
        for (byte j = 0; j < 2; j++) {
            lint block_seed = seed->value + (seed_offset+=seed_shift);
            const color wood_color = vary_color(realm_color(world, e, (theme_pick) theme_pick_wood), block_seed, 0.3f);
            char* name = j ? "door" : "bed";
            const byte max_depth = block_furniture_depth(1);
            entity model = spawn_model_lods_generated(world, e, name, j ? block_graph_door : block_graph_bed, wood_color, max_depth, block_seed);
            entity e2 = spawn_realm_block_model(world, e, block_seed, name, wood_color, 1, max_depth, model, model, direction_front);
            zox_setv(e2, BlockSize, (j ? (int3) { 1, 2, 1 } : (int3) { 2, 1, 1 }));
            zox_add_id(e2, j ? zox_id(BlockDoor) : zox_id(BlockBed));
            if (j) {
                zox_setv(e2, BlockLightPass, block_light_pass_open);    // light through it only while it's open
                zox_setv(e2, BlockCollider, zox_block_open);            // walked through only while it's open
            }
            link_hit_sound(world, e2, e, &hit_sound_wood);
        }
        // the filler: the rest of a bed's or door's box, solid, drawn by its base, no item (items/fun/multi_block.c)
        {
            SpawnBlock filler_data = {
                .name = "filler",
                .prefab = prefab_block_base,
                .model_type = zox_block_vox,
                .tag = zox_id(BlockFiller),
                .color = color_white,
            };
            entity e2 = spawn_block_vox_meta(world, filler_data);
            zox_setv(e2, BlockLightPass, 1);   // a bed's: light passes (a door has its own filler)
            zox_set_parent(world, e2, e);
            link_hit_sound(world, e2, e, &hit_sound_wood);
        }
        // water: see through, walked through, its texture moves; last, the blocks before it keep their indices
        {
            lint block_seed = seed->value + (seed_offset+=seed_shift);
            color water_color = realm_color(world, e, (theme_pick) theme_pick_water);
            water_color.a = zox_water_alpha;
            entity e2 = spawn_realm_block_textured(world, e, prefab_texture_water, block_seed, "water", water_color);
            zox_add(e2, BlockWater);
            zox_setv(e2, BlockWaterLevel, zox_water_level_source);
            zox_setv(e2, BlockMaterial, zox_block_material_liquid);
            zox_setv(e2, BlockCollider, zox_block_air);
            zox_setv(e2, BlockLightPass, 1);
            link_hit_sound(world, e2, e, &hit_sound_water);
            // flowing water, a block a level (7 to 1, thinner as it spreads, src/terrains/voxel/sys/water_flow.c), after it: no
            //  texture of their own (liquid meshes bind the first liquid's, water's), no items
            for (byte level = zox_water_level_source - 1; level >= 1; level--) {
                char name[16];
                snprintf(name, sizeof(name), "water %i", level);
                entity e3 = zox_ins(world, prefab_block);
                set_ZoxName(world, e3, name);
                zox_set_unique_name(e3, name);
                zox_setv(e3, Seed, block_seed + level);
                zox_setv(e3, Color, water_color);
                zox_add(e3, BlockBaked);
                zox_add(e3, SingleTextureBlock);
                zox_add(e3, BlockWaterFlowing);
                zox_setv(e3, BlockWaterLevel, level);
                zox_setv(e3, BlockMaterial, zox_block_material_liquid);
                zox_setv(e3, BlockCollider, zox_block_air);
                zox_setv(e3, BlockLightPass, 1);
                zox_set_parent(world, e3, e);
                zox_link(world, e3, LiquidLink, e2);
                link_hit_sound(world, e3, e, &hit_sound_water);
            }
        }
        // the street lamp: 1 x 3 x 1 blocks, in towns beside roads (towns/sys/walls.c), its light seeded at its head
        //  there; last, the blocks before it keep their indices
        {
            lint block_seed = seed->value + (seed_offset+=seed_shift);
            const color metal_color = vary_color(realm_color(world, e, (theme_pick) theme_pick_metal), block_seed, 0.3f);
            const byte max_depth = block_furniture_depth(2);
            entity model = spawn_model_lods_generated(world, e, "street lamp", block_graph_lamp, metal_color, max_depth, block_seed);
            entity e2 = spawn_realm_block_model(world, e, block_seed, "street lamp", metal_color, 1, max_depth, model, model, direction_front);
            zox_setv(e2, BlockSize, ((int3) { 1, 3, 1 }));
            zox_setv(e2, BlockLight, 220);
            zox_setv(e2, BlockLightOffset, ((byte3) { 0, 2, 0 }));
            zox_add(e2, BlockLamp);
            link_hit_sound(world, e2, e, &hit_sound_stone);
        }
        // a door's filler: as the filler, but it stops light while its door's shut (block_filler_voxel picks it for
        //  blocks passing light so); last, the blocks before it keep their indices
        {
            SpawnBlock filler_data = {
                .name = "door filler",
                .prefab = prefab_block_base,
                .model_type = zox_block_vox,
                .tag = zox_id(BlockFiller),
                .color = color_white,
            };
            entity e2 = spawn_block_vox_meta(world, filler_data);
            zox_setv(e2, BlockLightPass, block_light_pass_open);
            zox_setv(e2, BlockCollider, zox_block_open);
            zox_set_parent(world, e2, e);
            link_hit_sound(world, e2, e, &hit_sound_wood);
        }
        // oil: a liquid as water is (it flows, it's swum in), dark and its own mesh (zox_block_material_oil), its
        //  flowing blocks after it; last, the blocks before it keep their indices
        {
            lint block_seed = seed->value + (seed_offset+=seed_shift);
            color oil_color = realm_color(world, e, (theme_pick) theme_pick_oil);
            oil_color.a = 230;
            entity e2 = spawn_realm_block_textured(world, e, prefab_texture_water, block_seed, "oil", oil_color);
            zox_add(e2, BlockOil);
            zox_setv(e2, BlockWaterLevel, zox_water_level_source);
            zox_setv(e2, BlockMaterial, zox_block_material_oil);
            zox_setv(e2, BlockCollider, zox_block_air);
            zox_setv(e2, BlockLightPass, 1);
            link_hit_sound(world, e2, e, &hit_sound_water);
            for (byte level = zox_water_level_source - 1; level >= 1; level--) {
                char name[16];
                snprintf(name, sizeof(name), "oil %i", level);
                entity e3 = zox_ins(world, prefab_block);
                set_ZoxName(world, e3, name);
                zox_set_unique_name(e3, name);
                zox_setv(e3, Seed, block_seed + level);
                zox_setv(e3, Color, oil_color);
                zox_add(e3, BlockBaked);
                zox_add(e3, SingleTextureBlock);
                zox_add(e3, BlockWaterFlowing);
                zox_setv(e3, BlockWaterLevel, level);
                zox_setv(e3, BlockMaterial, zox_block_material_oil);
                zox_setv(e3, BlockCollider, zox_block_air);
                zox_setv(e3, BlockLightPass, 1);
                zox_set_parent(world, e3, e);
                zox_link(world, e3, LiquidLink, e2);
                link_hit_sound(world, e3, e, &hit_sound_water);
            }
        }
        // a gravity cube: a right click switches it on or off (ActiveOctree), on it pulls round it its way
        //  (src/terrains/voxel/gravity); last, the blocks before it keep their indices
        //  - its models a blueprint seeded by the realm (models/ins/block_blueprint.c), cyberpunk: two VoxAnimations
        //    played on each placed one (a block vox, ModelAnimated), off (lights chasing round) and on (its
        //    ActiveModelLink, a rune lit too)
        {
            lint block_seed = seed->value + (seed_offset+=seed_shift);
            const color gravity_color = realm_color(world, e, (theme_pick) theme_pick_magic);
            const entity graph = spawn_model_nodegraph_gravity_cube(world, e);
            const byte depth = block_model_depth();
            const entity2 off = spawn_blueprint_animation(world, e, graph, block_seed, "gravity cube off", depth, gravity_cube_frames,
                gravity_cube_fps, 0);
            const entity2 on = spawn_blueprint_animation(world, e, graph, block_seed, "gravity cube on", depth, gravity_cube_frames,
                gravity_cube_fps, 1);
            entity e2 = spawn_realm_block_model(world, e, block_seed, "gravity cube", gravity_color, 1, depth, off.x, off.y,
                direction_front);
            zox_set_link(world, e2, ActiveModelLink, on.x);
            zox_add(e2, ModelAnimated);
            zox_add(e2, BlockGravity);
            zox_add(e2, BlockPointed);   // pulls the way its placer looked, any of 6
            link_hit_sound(world, e2, e, &hit_sound_stone);
        }
        // a chest: 1 x 1 x 1, one model, placed facing its placer (BlockFacing, its block data), in dungeons' treasure
        //  rooms (dungeons/sys/chunks.c); opened, its lid cut from that model swings (vodes/chests); last, the blocks
        //  before it keep their indices
        {
            lint block_seed = seed->value + (seed_offset+=seed_shift);
            const color wood_color = vary_color(realm_color(world, e, (theme_pick) theme_pick_wood), block_seed, 0.3f);
            const byte max_depth = block_model_depth();
            entity model = spawn_model_lods_generated(world, e, "chest", block_graph_chest, wood_color, max_depth, block_seed);
            entity e2 = spawn_realm_block_model(world, e, block_seed, "chest", wood_color, 1, max_depth, model, model, direction_front);
            zox_add(e2, BlockChest);
            zox_add(e2, BlockFacing);
            link_hit_sound(world, e2, e, &hit_sound_wood);
        }
        // ores: the realm's seed picks 3 to 6, each a rarity (common the likeliest), named by its seed (its type the
        //  BlockOre tag), its colour its rarity's (ore_color), veins in the theme's stone; in the ground's stone
        //  (heights/sys/landfill.c); last, the blocks before them keep their indices
        {
            uint random = (uint) (seed->value + (seed_offset+=seed_shift));
            const color stone_color = realm_color(world, e, (theme_pick) theme_pick_stone);
            const byte count = 3 + noise_rand(&random) % 4;
            for (byte j = 0; j < count; j++) {
                lint block_seed = seed->value + (seed_offset+=seed_shift);
                const uint roll = noise_rand(&random) % 100;
                const byte rarity = roll < 40 ? 0 : roll < 65 ? 1 : roll < 83 ? 2 : roll < 95 ? 3 : 4;
                const color ore = ore_color(world, e, rarity, block_seed);
                char name[32];
                generate_name((uint) block_seed, name);
                entity model = spawn_model_ore(world, e, block_seed, stone_color, ore, rarity_tag(rarity));
                entity e2 = spawn_realm_block_solid(world, prefab_block_baked, e, block_seed, name, ore, model, dbg_log);
                zox_add(e2, BlockOre);
                zox_add_id(e2, rarity_tag(rarity));
                zox_setv(e2, BlockHealth, ((float2) { 10 + rarity * 3, 16 + rarity * 4 }));
                link_hit_sound(world, e2, e, &hit_sound_stone);
            }
        }
        // a home's: a bedside table, a table lamp on it, stairs, a window (towns/fun/home.c), 1 x 1 x 1, placed facing
        //  their placer, light passing them; last, the blocks before them keep their indices
        {
            lint block_seed = seed->value + (seed_offset+=seed_shift);
            const color wood_color = vary_color(realm_color(world, e, (theme_pick) theme_pick_wood), block_seed, 0.3f);
            const color metal_color = realm_color(world, e, (theme_pick) theme_pick_metal);
            spawn_home_block(world, e, block_seed, "table", block_graph_table, wood_color, zox_id(BlockTable));
            const entity lamp = spawn_home_block(world, e, block_seed + 1, "table lamp", block_graph_table_lamp, metal_color,
                zox_id(BlockTableLamp));
            zox_setv(lamp, BlockLight, 200);
            const entity stairs = spawn_home_block(world, e, block_seed + 2, "stairs", block_graph_stairs, wood_color,
                zox_id(BlockStairs));
            zox_setv(stairs, BlockCollider, zox_block_stairs);
            spawn_home_block(world, e, block_seed + 3, "window", block_graph_window, wood_color, zox_id(BlockWindow));
            spawn_home_block(world, e, block_seed + 4, "pot plant", block_graph_pot_plant,
                vary_color(realm_color(world, e, (theme_pick) theme_pick_wood), block_seed + 4, 0.5f), zox_id(BlockPotPlant));
            spawn_home_block(world, e, block_seed + 5, "bookshelf", block_graph_bookshelf,
                vary_color(realm_color(world, e, (theme_pick) theme_pick_wood), block_seed + 5, 0.5f), zox_id(BlockBookshelf));
            spawn_home_block(world, e, block_seed + 6, "barrel", block_graph_barrel,
                vary_color(realm_color(world, e, (theme_pick) theme_pick_wood), block_seed + 6, 0.5f), zox_id(BlockBarrel));
            spawn_home_block(world, e, block_seed + 7, "crate", block_graph_crate,
                vary_color(realm_color(world, e, (theme_pick) theme_pick_wood), block_seed + 7, 0.5f), zox_id(BlockCrate));
            spawn_home_block(world, e, block_seed + 8, "anvil", block_graph_anvil,
                vary_color(realm_color(world, e, (theme_pick) theme_pick_metal), block_seed + 8, 0.3f), zox_id(BlockAnvil));
            spawn_home_block(world, e, block_seed + 9, "hay bale", block_graph_hay_bale,
                vary_color(realm_color(world, e, (theme_pick) theme_pick_sand), block_seed + 9, 0.3f), zox_id(BlockHayBale));
            spawn_home_block(world, e, block_seed + 10, "woodpile", block_graph_woodpile,
                vary_color(realm_color(world, e, (theme_pick) theme_pick_wood), block_seed + 10, 0.5f), zox_id(BlockWoodpile));
            spawn_home_block(world, e, block_seed + 11, "flower box", block_graph_flower_box,
                vary_color(realm_color(world, e, (theme_pick) theme_pick_wood), block_seed + 11, 0.5f), zox_id(BlockFlowerBox));
            spawn_home_block(world, e, block_seed + 12, "lantern post", block_graph_lantern_post,
                vary_color(realm_color(world, e, (theme_pick) theme_pick_wood), block_seed + 12, 0.5f), zox_id(BlockLanternPost));
            spawn_home_block(world, e, block_seed + 13, "beehive", block_graph_beehive,
                vary_color(realm_color(world, e, (theme_pick) theme_pick_wood), block_seed + 13, 0.5f), zox_id(BlockBeehive));
            spawn_home_block(world, e, block_seed + 14, "cauldron", block_graph_cauldron,
                vary_color(realm_color(world, e, (theme_pick) theme_pick_metal), block_seed + 14, 0.3f), zox_id(BlockCauldron));
        }
        zox_add(e, BlocksDirty);
        if (dbg_log) {
            zox_log("Realm [%s] Spawning [Blocks]", zox_get_name(e));
        }
    }
    zox_sys_on_end();
} zoxd_system(blocks_realm_spawn_system);
