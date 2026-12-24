entity spawn_model_soil(
    ecs* world,
    const char* name,
    entity parent,
    lint seed,
    color block_color,
    float noise,
    entity graph)
{
    entity e = spawn_vox_generated_invisible(
        world,
        prefab_vox_generated,
        block_color);
    {
        char name2[64];
        snprintf(name2, sizeof(name2), "model_%s", name);
        zox_name(name2);
    }
    zox_add(e, BakeModel);
    zox_setv(e, Seed, seed);
    zox_setv(e, VoxUniqueColors, 8);
    zox_setv(e, VoxColorRange, 0.34f);
    zox_setv(e, VRegions, 0);    // TODO: Remove property
    zox_set_parent(world, e, parent);
    set_block_vox_graph(world, e, graph);
    return e;
}

entity spawn_model_soil_grass(
    ecs* world,
    entity parent,
    lint seed,
    color soil_color,
    color grass_color,
    float noise)
{
    entity e = spawn_vox_generated_invisible(
        world,
        prefab_vox_generated,
        grass_color);
    zox_set_unique_name(e, "model_soil_grass");
    zox_set_parent(world, e, parent);
    zox_add(e, BakeModel);
    zox_setv(e, Seed, seed);   // its own pattern (its block's seed), not the prefab's
    zox_setv(e, SecondaryColor, soil_color);
    zox_setv(e, VoxUniqueColors, 6);
    zox_setv(e, VoxColorRange, noise);
    zox_setv(e, VRegions, 0);
    set_block_vox_graph(world, e, block_graph_blended);
    return e;
}

entity spawn_model_wood(
    ecs *world,
    entity parent,
    lint seed,
    color block_color)
{
    entity e = spawn_vox_generated_invisible(
        world,
        prefab_vox_generated,
        block_color);
    zox_set_unique_name(e, "model_wood");
    zox_add(e, BakeModel);
    zox_setv(e, Seed, seed);   // its own pattern (its block's seed), not the prefab's
    zox_setv(e, VoxUniqueColors, 8);
    zox_setv(e, VoxColorRange, 0.34f);
    set_block_vox_graph(world, e, block_graph_wood);
    zox_set_parent(world, e, parent);   // the realm owns it, it leaked ending a game (tst end_game_cleanup)
    return e;
}

entity spawn_model_stone(
    ecs *world,
    entity parent,
    lint seed,
    color block_color)
{
    entity e = spawn_vox_generated_invisible(
        world,
        prefab_vox_generated,
        block_color);
    zox_set_unique_name(e, "model_stone");
    zox_add(e, BakeModel);
    zox_setv(e, Seed, seed);   // its own pattern (its block's seed), not the prefab's
    zox_setv(e, VRegions, 80);
    zox_setv(e, VoxColorRange, 0.15f);
    zox_set_parent(world, e, parent);   // the realm owns it, it leaked ending a game (tst end_game_cleanup)
    set_block_vox_graph(world, e, block_graph_stone);
    return e;
}

// an ore: stone of stone_color, veins of ore_color, its rarity's tag on it (more veins, glinting, as it's rarer)
entity spawn_model_ore(ecs* world, entity parent, lint seed, color stone_color, color ore_color, entity rarity) {
    const entity e = spawn_vox_generated_invisible(world, prefab_vox_generated, stone_color);
    zox_set_unique_name(e, "model_ore");
    zox_add(e, BakeModel);
    zox_setv(e, Seed, seed);
    zox_setv(e, VRegions, 80);
    zox_setv(e, VoxColorRange, 0.15f);
    zox_setv(e, SecondaryColor, ore_color);
    zox_add_id(e, rarity);
    zox_set_parent(world, e, parent);
    set_block_vox_graph(world, e, block_graph_ore);
    return e;
}

entity spawn_model_bricks(
    ecs *world,
    entity parent,
    lint seed,
    color block_color,
    color cracks_color)
{
    entity e = spawn_vox_generated_invisible(
        world,
        prefab_vox_generated,
        block_color);
    zox_set_unique_name(e, "model_bricks");
    zox_add(e, BakeModel);
    zox_setv(e, Seed, seed);   // its own pattern (its block's seed), not the prefab's
    zox_setv(e, SecondaryColor, cracks_color);
    set_block_vox_graph(world, e, block_graph_bricks);
    zox_set_parent(world, e, parent);   // the realm owns it, it leaked ending a game (tst end_game_cleanup)
    return e;
}

entity spawn_model_road(
    ecs *world,
    entity parent,
    lint seed,
    color block_color)
{
    entity e = spawn_vox_generated_invisible(
        world,
        prefab_vox_generated,
        block_color);
    zox_set_unique_name(e, "model_road");
    zox_add(e, BakeModel);
    zox_setv(e, Seed, seed);   // its own pattern (its block's seed), not the prefab's
    zox_setv(e, VoxUniqueColors, 8);
    zox_setv(e, VoxColorRange, 0.24f);
    zox_set_parent(world, e, parent);   // the realm owns it, it leaked ending a game (tst end_game_cleanup)
    set_block_vox_graph(world, e, block_graph_road);
    return e;
}
