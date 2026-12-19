// oil: a liquid as water is (it flows, it's swum in), dark and its own mesh (zox_block_material_oil), its flowing
//  levels after it (spawn_zoxel_liquid_levels)
entity spawn_zoxel_block_oil(ecs* world, entity realm, lint realm_seed) {
    const lint seed = seed_of(realm_seed, "oil", 0);
    color fill = realm_color(world, realm, (theme_pick) theme_pick_oil);
    fill.a = 230;
    const entity e = spawn_realm_block_textured(world, realm, prefab_texture_water, seed, "oil", fill);
    zox_add(e, BlockOil);
    zox_setv(e, BlockWaterLevel, zox_water_level_source);
    zox_setv(e, BlockMaterial, zox_block_material_oil);
    zox_setv(e, BlockCollider, zox_block_air);
    zox_setv(e, BlockLightPass, 1);
    link_hit_sound(world, e, realm, &hit_sound_water);
    spawn_zoxel_liquid_levels(world, realm, e, "oil", seed, fill, zox_block_material_oil);
    return e;
}
