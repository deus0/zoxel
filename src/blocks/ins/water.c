// a liquid's flowing blocks, a block a level (7 to 1, thinner as it spreads, terrains/voxel/sys/water_flow.c), after
//  its source: no texture of their own (liquid meshes bind the first liquid's, water's), no items
static inline void spawn_zoxel_liquid_levels(ecs* world, entity realm, entity source, const char* name, lint seed,
    color fill, byte material)
{
    for (byte level = zox_water_level_source - 1; level >= 1; level--) {
        char level_name[16];
        snprintf(level_name, sizeof(level_name), "%s %i", name, level);
        entity e = zox_ins(world, prefab_block);
        set_ZoxName(world, e, level_name);
        zox_set_unique_name(e, level_name);
        zox_setv(e, Seed, seed + level);
        zox_setv(e, Color, fill);
        zox_add(e, BlockBaked);
        zox_add(e, SingleTextureBlock);
        zox_add(e, BlockWaterFlowing);
        zox_setv(e, BlockWaterLevel, level);
        zox_setv(e, BlockMaterial, material);
        zox_setv(e, BlockCollider, zox_block_air);
        zox_setv(e, BlockLightPass, 1);
        zox_set_parent(world, e, realm);
        zox_link(world, e, LiquidLink, source);
        link_hit_sound(world, e, realm, &hit_sound_water);
    }
}

// water: see through, walked through, its texture moves; its flowing levels after it
entity spawn_zoxel_block_water(ecs* world, entity realm, lint realm_seed) {
    const lint seed = seed_of(realm_seed, "water", 0);
    color fill = realm_color(world, realm, (theme_pick) theme_pick_water);
    fill.a = zox_water_alpha;
    const entity e = spawn_realm_block_textured(world, realm, prefab_texture_water, seed, "water", fill);
    zox_add(e, BlockWater);
    zox_setv(e, BlockWaterLevel, zox_water_level_source);
    zox_setv(e, BlockMaterial, zox_block_material_liquid);
    zox_setv(e, BlockCollider, zox_block_air);
    zox_setv(e, BlockLightPass, 1);
    link_hit_sound(world, e, realm, &hit_sound_water);
    spawn_zoxel_liquid_levels(world, realm, e, "water", seed, fill, zox_block_material_liquid);
    return e;
}
